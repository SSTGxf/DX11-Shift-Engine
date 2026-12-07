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
#include <fstream>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "audio/multi_title_audio.h"
#include "audio/vfs_audio_host.h"
#include "audio/video_decoder.h"
#include "cars/livery_compositor.h"
#include "drive/motorsport_sim.h"
#include "drive/surface_types.h"
#include "drive/vehicle.h"
#include "games/demo_arcade/demo_arcade_module.h"
#include "games/fh2/fh2_module.h"
#include "games/fh2/fh2_profile_export.h"
#include "games/fh2/fh2_session.h"
#include "games/fh2/fh2_showcases.h"
#include "games/fm3/fm3_module.h"
#include "games/fm3/fm3_session.h"
#include "games/fm4/fm4_career.h"
#include "games/fm4/fm4_module.h"
#include "minimap_hud.h"
#include "race/race_director.h"
#include "race/racing_line_provider.h"
#include "render/procedural_vfx.h"
#include "render/render_depth.h"
#include "render/scene_host.h"
#include "render/showroom_camera.h"
#include "render/world_lights.h"
#include "renderer.h"
#include "rhi/rhi.h"
#include "runtime/asset_audit.h"
#include "runtime/camera_rig.h"
#include "runtime/control_mapper.h"
#include "runtime/replay_rewind.h"
#include "runtime/session_hud.h"
#include "runtime/session_post.h"
#include "screens/photo_mode_session.h"
#include "screens/shell_host.h"
#include "shift/catalog/racing_catalog.h"
#include "shift/catalog/string_table_resolver.h"
#include "shift/core/string_utils.h"
#include "shift/vfs/vfs.h"
#include "telemetry_hud.h"
#include "titles/fh2/fh2_audio_adapter.h"
#include "titles/fh2/fh2_ftue_screens.h"
#include "titles/fh2/fh2_gps_checkpoints.h"
#include "titles/fh2/fh2_hud_overlays.h"
#include "titles/fh2/fh2_parity_hooks.h"
#include "titles/fh2/fh2_retail_ui.h"
#include "titles/fh2/fh2_retail_ui_tiles.h"
#include "titles/fh2/fh2_road_director.h"
#include "titles/fh2/fh2_world_fx.h"
#include "titles/fm4/fm4_autovista.h"
#include "ui.h"
#include "ui/ui4_gpu_bridge.h"
#include "ui4_tree_export.h"
#include "wave_d_physics_bridge.h"
#include "world/material_profile.h"
#include "world/sky_lighting.h"
#include "world/smashables.h"
#include "world/tod.h"
#include "world/vfx.h"
#include "world/world_anim.h"
#include "world/world_backend.h"

namespace carview {
namespace {

namespace fs = std::filesystem;
using shift::core::lower_ascii;
using shift::core::upper_ascii;

bool ends_with_ci(std::string_view s, std::string_view suffix) {
  return shift::core::iends_with_ascii(s, suffix);
}

uint32_t title_hud_accent(std::string_view badge) {
  if (badge == "FM4") return ui::rgba(198, 28, 42, 255);
  if (badge == "FM3") return ui::rgba(220, 44, 40, 255);
  if (badge == "ARC") return ui::rgba(44, 206, 252, 255);
  return ui::rgba(246, 152, 24, 255);
}

void build_gpu_hud(Renderer& renderer, Ui4GpuBridge& ui_bridge, DigitalGaugeRttHost& gauge_host,
                   MultiGameUi4Host* ui4_host, const shift::ui::UiViewModel& ui_vm, float dt_seconds,
                   const drive::Vehicle& vehicle, const drive::ConsumablesState& consumables,
                   const race::RacerProgress* player_prog, const race::IRacingLineProvider* minimap_line,
                   std::span<const MinimapCarMarker> minimap_cars, size_t total_cars, TelemetryPage tel_page,
                   bool is_fh2, std::string_view active_hub, std::string_view badge, std::string_view car_media,
                   std::string_view track_label, std::string_view gpu_label, std::string_view cam_label,
                   std::string_view radio_label, std::string_view vo_subtitle, std::string_view career_status,
                   const HudModeOverlay& mode_overlay, uint32_t fb_w, uint32_t fb_h, bool metric_units,
                   ui::List& out_ui, const Fh2RetailMenuContext* fh2_menu_ctx = nullptr,
                   bool* out_fh2_retail_hud_drawn = nullptr) {
  SessionHudParams sp{};
  sp.renderer = &renderer;
  sp.ui_bridge = &ui_bridge;
  sp.gauge_host = &gauge_host;
  sp.ui4_host = ui4_host;
  sp.ui_vm = &ui_vm;
  sp.dt_seconds = dt_seconds;
  sp.vehicle = &vehicle;
  sp.consumables = &consumables;
  sp.player_prog = player_prog;
  sp.minimap_line = minimap_line;
  sp.minimap_cars = minimap_cars;
  sp.total_cars = total_cars;
  sp.tel_page = tel_page;
  sp.accent_rgba = title_hud_accent(badge);
  sp.suppress_showroom_dev_hud = is_fh2;
  sp.active_hub = active_hub;
  sp.badge = badge;
  sp.car_media = car_media;
  sp.track_label = track_label;
  sp.gpu_label = gpu_label;
  sp.cam_label = cam_label;
  sp.radio_label = radio_label;
  sp.vo_subtitle = vo_subtitle;
  sp.career_status = career_status;
  sp.mode_overlay = &mode_overlay;
  sp.fb_w = fb_w;
  sp.fb_h = fb_h;
  sp.metric_units = metric_units;
  const TitleHudHooks hooks = is_fh2 ? make_fh2_hud_hooks(fh2_menu_ctx) : TitleHudHooks{};
  build_session_hud(sp, hooks, out_ui, out_fh2_retail_hud_drawn);
}

}  // namespace

int run_multi_game_drive(const DriveConfig& cfg, const shift::IGameModule& game_module) {
  const shift::GameDescriptor& desc = game_module.descriptor();
  const std::string& game_id = desc.id;
  const shift::FormatFamilyKind format_family = desc.format_family;
  const bool is_third_party = (format_family == shift::FormatFamilyKind::kThirdParty);
  const bool is_fh2 = (game_id == "fh2");
  const bool is_fm3 = (game_id == "fm3");
  const bool is_fm4 = (game_id == "fm4");
  if (!is_fh2 && !is_fm3 && !is_fm4 && !is_third_party) {
    std::fprintf(stderr, "carview: unsupported multi-game id '%s'\n", game_id.c_str());
    return 2;
  }

  fs::path game_root = cfg.game_root_given;
  fs::path fm4_dlc_root = cfg.dlc_dir;
  if (is_fm4 && fm4_dlc_root.empty()) {
    if (const char* env_dlc = std::getenv("SHIFT_FM4_DLC_DIR"); env_dlc && *env_dlc) fm4_dlc_root = env_dlc;
  }
  if (!is_third_party && game_root.empty()) {
    const char* env_primary = is_fh2 ? std::getenv("SHIFT_FH2_ISO")
                                     : (is_fm4 ? std::getenv("SHIFT_FM4_ROOT") : std::getenv("SHIFT_FM3_ROOT"));
    const char* env_alt = is_fh2 ? std::getenv("SHIFT_FH2_ROOT") : (is_fm4 ? std::getenv("SHIFT_FM4_ISO") : nullptr);
    if (env_primary && *env_primary) game_root = env_primary;
    else if (env_alt && *env_alt) game_root = env_alt;
  }
  if (!is_third_party && game_root.empty() && !(is_fm4 && (!fm4_dlc_root.empty() || !cfg.tu_path.empty()))) {
    std::fprintf(stderr, "carview: --game %s requires --game-dir <disc-dir-or-iso>%s\n", game_id.c_str(),
                 is_fm4 ? " (or --dlc-dir <stfs-dir>)" : "");
    return 2;
  }

  shift::vfs::VirtualFileSystem vfs;
  std::string err;
  ft360::Forza360Layout layout;
  const std::string badge = desc.short_name.empty() ? game_id : desc.short_name;
  const std::string default_car = game_module.default_car_media_name();
  const std::string default_world = game_module.default_world_name();
  const world::MaterialProfile mat_profile = world::material_profile_for_game(game_id);
  drive::HandlingPolicyConfig handling_policy = drive::handling_policy_for_game(game_id);
  if (cfg.sim_steering) {
    handling_policy.simulation_steering = true;
  }
  drive::MotorsportTuning tuning{};

  shift::games::fh2::Fh2GameModule fh2_mod;
  shift::games::fm3::Fm3GameModule fm3_mod;
  shift::games::fm4::Fm4GameModule fm4_mod;

  if (is_fh2) {
    layout = fh2_mod.layout();
    fs::path tu_root = cfg.tu_path;
    if (tu_root.empty()) {
      if (const char* env_tu = std::getenv("SHIFT_FH2_TU"); env_tu && *env_tu) tu_root = env_tu;
    }
    const fs::path* tu_ptr = tu_root.empty() ? nullptr : &tu_root;
    shift::games::fh2::Fh2MountStats fh2_mstats{};
    if (!fh2_mod.mount_content(vfs, game_root, &cfg.resolved_state_paths.root, &err, tu_ptr, &fh2_mstats)) {
      std::fprintf(stderr, "carview(fh2): mount failed: %s\n", err.c_str());
      return 1;
    }
    if (fh2_mstats.tu_mounted) {
      std::printf("[FH2] tu2: mounted=1 pkgs=%zu files=%zu media_zip=%zu title='%s'\n", fh2_mstats.tu_packages_mounted,
                  fh2_mstats.tu_file_count, fh2_mstats.tu_media_zip_members, fh2_mstats.tu_display_name.c_str());
    }
    const auto fh2_detected_edition = shift::games::fh2::detect_fh2_edition(vfs);
    std::printf("[FH2] edition: %s\n",
                fh2_detected_edition == shift::games::fh2::Fh2EditionKind::kFastAndFurious
                    ? "Fast & Furious (4D530AB5)"
                    : "Base Southern Europe (4D530AA4)");
  } else if (is_fm3) {
    layout = fm3_mod.layout();
    fs::path disc2_root = cfg.disc2_path;
    if (disc2_root.empty()) {
      if (const char* env_d2 = std::getenv("SHIFT_FM3_DISC2"); env_d2 && *env_d2) disc2_root = env_d2;
    }
    const fs::path* d2_ptr = disc2_root.empty() ? nullptr : &disc2_root;
    if (!fm3_mod.mount_content(vfs, game_root, d2_ptr, &cfg.resolved_state_paths.root, &err)) {
      std::fprintf(stderr, "carview(fm3): mount failed: %s\n", err.c_str());
      return 1;
    }
    if (d2_ptr) {
      std::printf("[FM3] disc2: mounted STFS overlay (%s)\n", disc2_root.filename().string().c_str());
    }
  } else if (is_fm4) {
    layout = fm4_mod.layout();
    fs::path disc2_root = cfg.disc2_path;
    if (disc2_root.empty()) {
      if (const char* env_d2 = std::getenv("SHIFT_FM4_DISC2"); env_d2 && *env_d2) disc2_root = env_d2;
    }
    fs::path tu_root = cfg.tu_path;
    if (tu_root.empty()) {
      if (const char* env_tu = std::getenv("SHIFT_FM4_TU"); env_tu && *env_tu) tu_root = env_tu;
    }
    const fs::path* d2_ptr = disc2_root.empty() ? nullptr : &disc2_root;
    const fs::path* tu_ptr = tu_root.empty() ? nullptr : &tu_root;
    const fs::path* dlc_ptr = fm4_dlc_root.empty() ? nullptr : &fm4_dlc_root;
    shift::games::fm4::Fm4MountStats fm4_mstats{};
    if (!fm4_mod.mount_content(vfs, game_root, d2_ptr, tu_ptr, dlc_ptr, &cfg.resolved_state_paths.root, &fm4_mstats,
                               &err)) {
      std::fprintf(stderr, "carview(fm4): mount failed: %s\n", err.c_str());
      return 1;
    }
    std::printf("[FM4] mount: disc1=%d disc2=%d tu=%d dlc_pkgs=%zu dlc_files=%zu cars=%zu tracks=%zu\n",
                fm4_mstats.disc1_mounted ? 1 : 0, fm4_mstats.disc2_mounted ? 1 : 0, fm4_mstats.tu_mounted ? 1 : 0,
                fm4_mstats.dlc_packages_mounted, fm4_mstats.dlc_files_mounted, fm4_mstats.cars_discovered,
                fm4_mstats.tracks_discovered);
  }

  // 1. Open polymorphic IRacingCatalog (JSON-backed for third-party cartridges, schema-adaptive SQLite for ForzaTech).
  std::unique_ptr<shift::catalog::IRacingCatalog> catalog;
  std::string current_hub_name = cfg.hub_name;
  if (is_third_party) {
    auto arc_cat = std::make_unique<shift::games::demo_arcade::DemoArcadeJsonCatalog>();
    if (!arc_cat->load_builtin_defaults()) {
      std::fprintf(stderr, "carview(%s): builtin JSON catalog load failed\n", game_id.c_str());
      return 1;
    }
    catalog = std::move(arc_cat);
  } else if (is_fm3) {
    auto sql_cat = fm3_mod.open_catalog(vfs, &err);
    if (!sql_cat) {
      std::fprintf(stderr, "carview(fm3): catalog load failed: %s\n", err.c_str());
      return 1;
    }
    catalog = std::move(sql_cat);
  } else if (is_fm4) {
    auto fm4_cat = fm4_mod.open_catalog(vfs, &err);
    if (!fm4_cat) {
      std::fprintf(stderr, "carview(fm4): catalog load failed: %s\n", err.c_str());
      return 1;
    }
    catalog = std::move(fm4_cat);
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

  // 1b. Load real disc .str localization tables (Media/StringTables/<LANG>.zip + loose Disc 2 overlays; FM3-37, FH2-33, FH2-34, UI-11).
  shift::catalog::StringTableResolver loc;
  const std::string req_lang = cfg.language.empty() ? std::string("EN") : cfg.language;
  const std::string canonical_lang = shift::catalog::StringTableResolver::canonical_locale_code(req_lang);
  if (!is_third_party) {
    (void)loc.load_from_vfs(vfs, req_lang);
    if (catalog) {
      for (const auto& m : catalog->makes()) loc.register_make(m.manufacturer_code, m.display_name, m.icon_path);
    }
    carview::ui4::set_make_name_resolver(
        [&loc](std::string_view code) { return loc.lookup_make_name(code).value_or(std::string{}); });
    struct ResetMakeResolver {
      ~ResetMakeResolver() { carview::ui4::set_make_name_resolver({}); }
    } reset_make_resolver;
    std::printf("[%s] locale: requested=%s canonical=%s tables=%zu entries=%zu\n", badge.c_str(), req_lang.c_str(),
                canonical_lang.c_str(), loc.table_count(), loc.entry_count());
    ui::set_text_lookup([&loc](const std::string& ref) -> std::string {
      if (auto resolved = loc.resolve(ref)) return *resolved;
      return ref;
    });
  }
  auto resolve_localized_text = [&](std::string_view raw, std::string_view fallback) -> std::string {
    if (auto resolved = loc.resolve(raw)) return *resolved;
    if (!raw.empty() && !shift::catalog::StringTableResolver::is_unresolved_key(raw)) {
      return std::string(raw);
    }
    return std::string(fallback);
  };
  auto resolve_car_label = [&](std::string_view media_name) -> std::string {
    std::string lookup(media_name);
    if (lower_ascii(lookup).ends_with("_slod") && lookup.size() > 5u) {
      lookup.resize(lookup.size() - 5u);
    }
    if (catalog) {
      if (const auto* c = catalog->find_car_by_media(lookup)) {
        const auto* mk = catalog->find_make(c->make_id);
        return loc.resolve_car_name(c->display_name, c->media_name, mk ? mk->display_name : std::string_view{});
      }
    }
    return loc.resolve_car_name({}, lookup, {});
  };
  auto resolve_make_label = [&](int64_t make_id, std::string_view media_name) -> std::string {
    std::string raw_make;
    if (catalog) {
      if (const auto* mk = catalog->find_make(make_id)) raw_make = mk->display_name;
    }
    return loc.resolve_make_name(raw_make, media_name);
  };
  auto resolve_track_label = [&](std::string_view media_stem, std::string_view fallback) -> std::string {
    if (catalog && loc.table_count() > 0) {
      const std::string slo = lower_ascii(media_stem);
      for (const auto& t : catalog->tracks()) {
        if (lower_ascii(t.media_name) == slo || lower_ascii(t.short_name) == slo) {
          return loc.resolve_track_or_event_name(t.display_name, fallback);
        }
      }
    }
    if (auto resolved = loc.resolve(media_stem)) return *resolved;
    return std::string(fallback);
  };

  // 2. Open polymorphic IWorldBackend (DemoArcade procedural oval, FH2 Anthem/Showroom, or FM3 Circuit/Showroom).
  std::unique_ptr<world::IWorldBackend> backend;
  race::MlpCircuitData mlp;
  std::unique_ptr<race::MlpRacingLineProvider> mlp_provider;
  std::unique_ptr<race::OwtRacingLineProvider> owt_provider;
  const race::IRacingLineProvider* racing_line = nullptr;
  bool has_mlp = false;
  std::string track_label;

  std::string requested_world_name;
  if (!cfg.world_dir.empty()) {
    requested_world_name = cfg.world_dir.filename().string();
    if (requested_world_name.empty()) requested_world_name = cfg.world_dir.string();
  }
  bool autovista_active = cfg.autovista;
  const bool showroom_mode =
      cfg.showroom || autovista_active || (!requested_world_name.empty() && is_showroom_world_name(requested_world_name));
  std::string showroom_room = cfg.showroom_room;
  if (showroom_room.empty() && !requested_world_name.empty() && is_showroom_world_name(requested_world_name)) {
    showroom_room = requested_world_name;
  }
  if (showroom_room.empty()) {
    showroom_room = is_fh2 ? "uiautoshow" : (is_fm4 ? "Homespace" : (is_fm3 ? "UITrack" : default_world));
  }

  auto build_fallback_circuit_mlp_from_collision = [&](const world::IWorldBackend& wb, std::string_view stem,
                                                       race::MlpCircuitData& out_mlp) -> bool {
    const auto b = wb.bounds();
    if (!b.valid) return false;
    // Sample a coarse grid across collision bounds to locate the flattest wide drivable asphalt pad.
    const double min_x = b.min_pt[0], max_x = b.max_pt[0];
    const double min_z = b.min_pt[2], max_z = b.max_pt[2];
    const double span_x = max_x - min_x;
    const double span_z = max_z - min_z;
    if (span_x < 40.0 || span_z < 40.0) return false;

    double best_cx = 0.5 * (min_x + max_x);
    double best_cz = 0.5 * (min_z + max_z);
    double best_rx = std::clamp(span_x * 0.24, 45.0, 220.0);
    double best_rz = std::clamp(span_z * 0.24, 35.0, 140.0);
    int best_score = -1;

    // Probe candidate oval centers & radii for maximum grounded drivable samples with gentle slope.
    for (int gy = 0; gy <= 4; ++gy) {
      for (int gx = 0; gx <= 4; ++gx) {
        const double cx = min_x + span_x * (0.25 + 0.125 * double(gx));
        const double cz = min_z + span_z * (0.25 + 0.125 * double(gy));
        for (double scale : {0.28, 0.20, 0.14}) {
          const double rx = std::clamp(span_x * scale, 40.0, 220.0);
          const double rz = std::clamp(span_z * scale, 30.0, 140.0);
          int hits = 0;
          double y_min = 1e9, y_max = -1e9;
          for (int k = 0; k < 24; ++k) {
            const double ang = double(k) * (2.0 * 3.14159265358979323846 / 24.0);
            const double px = cx + std::cos(ang) * rx;
            const double pz = cz + std::sin(ang) * rz;
            double hy = 0.0;
            if (wb.collision().sample_height(px, pz, hy)) {
              ++hits;
              y_min = std::min(y_min, hy);
              y_max = std::max(y_max, hy);
            }
          }
          if (hits >= 20) {
            const double elev_span = y_max - y_min;
            const int score = hits * 100 - int(std::min(elev_span, 20.0) * 10.0) + int(rx * 0.15);
            if (score > best_score) {
              best_score = score;
              best_cx = cx;
              best_cz = cz;
              best_rx = rx;
              best_rz = rz;
            }
          }
        }
      }
    }

    if (best_score < 0) return false;
    out_mlp = race::MlpCircuitData{};
    out_mlp.track_stem = std::string(stem);
    out_mlp.line.version = 1;
    out_mlp.line.closed = true;
    constexpr int kPts = 96;
    out_mlp.line.points.reserve(kPts);
    for (int i = 0; i < kPts; ++i) {
      const double ang = double(i) * (2.0 * 3.14159265358979323846 / double(kPts));
      const double px = best_cx + std::cos(ang) * best_rx;
      const double pz = best_cz + std::sin(ang) * best_rz;
      double hy = double(wb.floor_y());
      (void)wb.collision().sample_height(px, pz, hy);
      // Tangent along increasing angle: (-sin(ang)*rx, cos(ang)*rz); left lateral is (-tz, tx) normalized * half_width.
      const double tx = -std::sin(ang) * best_rx;
      const double tz = std::cos(ang) * best_rz;
      const double tlen = std::max(1e-6, std::hypot(tx, tz));
      const double half_w = 9.0;
      race::AiLinePoint cp{};
      cp.x = float(px);
      cp.y = float(hy);
      cp.z = float(pz);
      cp.lx = float((-tz / tlen) * half_w);
      cp.ly = 0.0f;
      cp.lz = float((tx / tlen) * half_w);
      cp.offset = 0.0f;
      out_mlp.line.points.push_back(cp);
    }
    return !out_mlp.line.points.empty();
  };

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
    auto manifest = showroom_mode ? fh2_mod.showroom_manifest(showroom_room) : fh2_mod.default_world_manifest();
    double fx = 0.0, fz = 0.0;
    if (!showroom_mode) {
      if (cfg.have_spawn) {
        fx = cfg.spawn[0];
        fz = cfg.spawn[2];
        manifest.default_spawn = {float(cfg.spawn[0]), float(cfg.spawn[1]), float(cfg.spawn[2])};
        manifest.default_heading_rad = float(cfg.spawn[3]);
      } else if (!cfg.hub_name.empty()) {
        std::array<float, 3> hpos{};
        float hhead = 0.0f;
        if (world::try_hub_spawn_for_name(cfg.hub_name, hpos, &hhead)) {
          fx = hpos[0];
          fz = hpos[2];
          manifest.default_spawn = hpos;
          manifest.default_heading_rad = hhead;
        }
      }
    }
    if (!ow->open_from_vfs(vfs, manifest, fx, fz, showroom_mode ? 200.0 : 500.0, &err)) {
      std::fprintf(stderr, "carview(fh2): world '%s' load failed: %s\n", manifest.world_name.c_str(), err.c_str());
      return 1;
    }
    track_label = showroom_mode ? ("Showroom: " + showroom_room)
                                : (cfg.hub_name.empty() ? default_world : (default_world + " (" + cfg.hub_name + ")"));
    backend = std::move(ow);
  } else if (is_fm4) {
    std::string track_name =
        showroom_mode ? showroom_room : (requested_world_name.empty() ? default_world : requested_world_name);
    const auto avail_fm4_tracks = fm4_mod.discover_tracks(vfs);
    auto fm4_track_exists = [&](std::string_view candidate) -> bool {
      const std::string clo = lower_ascii(candidate);
      for (const auto& t : avail_fm4_tracks) {
        if (lower_ascii(t) == clo) return true;
      }
      return false;
    };
    if (!fm4_track_exists(track_name) && !avail_fm4_tracks.empty()) {
      // In standalone DLC/TU mode (e.g. Launch Track Pack without Disc 1), prefer PhysicsTrack (Benchmark High Speed Ring).
      track_name = avail_fm4_tracks.front();
      for (const auto& t : avail_fm4_tracks) {
        if (lower_ascii(t) == "physicstrack") {
          track_name = t;
          break;
        }
      }
    }
    auto ct = std::make_unique<world::CircuitTrackBackend>();
    const auto manifest =
        showroom_mode ? fm4_mod.showroom_manifest(track_name) : fm4_mod.circuit_manifest(track_name, "ribbon_00");
    if (!ct->open_from_vfs(vfs, manifest, /*max_rmb_models=*/0, &err)) {
      std::fprintf(stderr, "carview(fm4): track '%s' load failed: %s\n", track_name.c_str(), err.c_str());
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
      } else if (build_fallback_circuit_mlp_from_collision(*ct, manifest.mlp_stem, mlp)) {
        has_mlp = !mlp.line.points.empty();
      }
      if (has_mlp) {
        mlp_provider = std::make_unique<race::MlpRacingLineProvider>(mlp);
        racing_line = mlp_provider.get();
        std::printf("[FM4] mlp: stem=%s pts=%zu len=%.1fm\n", mlp.track_stem.c_str(), mlp.line.points.size(),
                    race::centre_length(mlp.line));
      }
    }
    backend = std::move(ct);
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

  // Resolve case-insensitive disc media/world directories when game_root is an extracted folder.
  fs::path media_dir;
  fs::path world_dir;
  if (!is_third_party && !game_root.empty()) {
    std::error_code ec;
    if (fs::is_directory(game_root, ec)) {
      media_dir = resolve_ci_dir(game_root, "media");
      if (media_dir.empty() && lower_ascii(game_root.filename().string()) == "media") {
        media_dir = game_root;
      }
      if (!media_dir.empty()) {
        const fs::path tracks_dir = resolve_ci_dir(media_dir, "tracks");
        if (!tracks_dir.empty()) {
          if (is_fh2) {
            world_dir = resolve_ci_dir(tracks_dir, "anthem");
          } else if (game_id == "fh1") {
            world_dir = resolve_ci_dir(tracks_dir, "colorado");
          } else if (!backend->manifest().world_name.empty()) {
            world_dir = resolve_ci_dir(tracks_dir, backend->manifest().world_name);
          }
        }
      }
    }
    if (world_dir.empty() && !cfg.world_dir.empty() && fs::is_directory(cfg.world_dir, ec)) {
      world_dir = cfg.world_dir;
    }
  }

  // 3. Load realtimesky.zip / TodSystem (FH2 open world) and instantiate pluggable ISkyLightingModel (ARCH-23).
  world::TodSystem tod_system;
  world::RealTimeSkyAssets sky_assets;
  world::TodState tod_state{};
  world::TodClock tod_clock{};
  tod_clock.set_hour(cfg.hour);
  tod_clock.speed_scale = cfg.day_length_scale;
  bool has_tod = false;
  if (is_fh2 && !showroom_mode) {
    if (tod_system.load_from_vfs(vfs, "media/tracks/anthem", nullptr)) {
      tod_state = tod_system.evaluate(tod_clock);
      has_tod = true;
    }
    (void)sky_assets.load_from_vfs(vfs, "media/realtimesky.zip", nullptr);
  }
  world::IblTodPreset tod_preset = world::parse_ibl_tod_preset(cfg.tod_preset);
  if (!cfg.tod_preset.empty() && !cfg.hour_explicit) {
    switch (tod_preset) {
      case world::IblTodPreset::kMorning: tod_clock.set_hour(8.0); break;
      case world::IblTodPreset::kNoon: tod_clock.set_hour(13.0); break;
      case world::IblTodPreset::kAfternoon: tod_clock.set_hour(15.5); break;
      case world::IblTodPreset::kDusk: tod_clock.set_hour(18.7); break;
      case world::IblTodPreset::kNight: tod_clock.set_hour(22.5); break;
    }
    if (has_tod) {
      tod_state = tod_system.evaluate(tod_clock);
    }
  }
  if (is_fm4 && cfg.tod_preset.empty() && cfg.hour_explicit) {
    double h = std::fmod(cfg.hour, 24.0);
    if (h < 0.0) h += 24.0;
    if (h < 5.5 || h >= 20.5) tod_preset = world::IblTodPreset::kNight;
    else if (h < 9.5) tod_preset = world::IblTodPreset::kMorning;
    else if (h < 15.0) tod_preset = world::IblTodPreset::kNoon;
    else if (h < 17.5) tod_preset = world::IblTodPreset::kAfternoon;
    else tod_preset = world::IblTodPreset::kDusk;
  }
  const auto sky_model = world::create_sky_lighting_model(
      backend->manifest(), &backend->lighting(), tod_preset, has_tod ? &tod_system : nullptr);
  world::SkyLightingSample sky_sample = sky_model->evaluate(float(tod_clock.hour()));
  std::printf("[%s] sky: %s (preset=%s, hour=%.1f, tod=%d, rtsky=%d)\n", badge.c_str(),
              std::string(sky_model->name()).c_str(), std::string(world::ibl_tod_preset_name(tod_preset)).c_str(),
              tod_clock.hour(), has_tod ? 1 : 0, sky_assets.loaded() ? 1 : 0);

  MultiGameShowroomCamera showroom_cam;
  if (showroom_mode) {
    const auto& sp = backend->manifest().default_spawn;
    showroom_cam.set_anchor(sp[0], backend->floor_y(), sp[2]);
    std::string room_cam_seq = cfg.cam_seq;
    if (room_cam_seq.empty() && is_fh2) {
      const std::string room_lo = lower_ascii(showroom_room);
      if (room_lo == "uiworkshop") room_cam_seq = "WorkshopCams.xml";
      else if (room_lo == "uipaintshop") room_cam_seq = "HomeSpaceCams";
    }
    (void)showroom_cam.load_from_vfs(vfs, game_id, room_cam_seq, cfg.cam_preset);
    std::printf("[%s] showroom-cam: %s (seqs=%zu presets=%zu anchor=%.1f,%.2f,%.1f)\n", badge.c_str(),
                showroom_cam.status_label().c_str(), showroom_cam.sequence_count(), showroom_cam.preset_count(), sp[0],
                backend->floor_y(), sp[2]);
  }

  // 4. Initialize real hardware GPU Renderer (Vulkan 1.3 / DX12) + unified SceneHost + UI4 DigitalGauge host.
  reset_multi_game_asset_audit(game_id);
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
  ropts.anisotropy = cfg.cli_aniso_explicit ? cfg.cli_graphics.anisotropy : 4.0f;
  configure_multi_game_depth_options(ropts.reverse_z, ropts.backface_cull);
  ropts.post.enabled = cfg.post_on;
  ropts.post.bloom = (cfg.bloom_flag != 0);
  ropts.post.exposure = (cfg.exposure_given > 0.0) ? float(cfg.exposure_given) : 0.36f;
  ropts.graphics = cfg.cli_graphics;
  if (!cfg.cli_scale_explicit && ropts.graphics.render_height == 0u) ropts.graphics.scale = 0;
  if (!cfg.cli_ssao_explicit && cfg.graphics_preset != "retail_360") ropts.graphics.ssao = modern::SsaoQuality::kHigh;
  if (!cfg.cli_sscs_explicit && cfg.graphics_preset != "retail_360")
    ropts.graphics.contact_shadows = modern::ContactShadows::kHigh;
  if (!cfg.cli_aa_explicit) ropts.graphics.aa = modern::AaMode::kFxaaWorld;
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
  if (cfg.display_brightness_explicit) {
    renderer.set_display_brightness_offset(Renderer::brightness_offset_for(cfg.display_brightness));
  }

  ui::set_gpu_atlas_mode(true);
  ui::atlas_reset();
  const size_t loaded_vfonts = load_disc_vfonts_from_vfs(vfs, game_id);
  std::fprintf(stderr, "[%s] vfonts: loaded=%zu vector_fonts=%d\n", badge.c_str(), loaded_vfonts,
               ui::vector_fonts_loaded() ? 1 : 0);
  auto flush_ui_atlas_patches = [&]() {
    for (auto& patch : ui::atlas_take_dirty_patches()) {
      if (patch.w > 0 && patch.h > 0 && !patch.rgba.empty()) {
        renderer.ui_atlas_put(patch.x, patch.y, patch.w, patch.h, std::move(patch.rgba));
      }
    }
  };

  // Probe & upload initial 16^3 3D Color Grading LUT (FH2 dynamicpost.zip / FM3+FM4 ColorGradingLookup.dds).
  world::PostZoneBlender zone_blender{};
  world::ColorLutBlender lut_blender{};
  world::ColorLut16 track_lut = world::ColorLut16::identity();
  world::ColorLut16 target_post_lut = world::ColorLut16::identity();
  bool has_track_lut = false;
  bool has_fh2_lut = false;
  bool have_uploaded_fh2_lut = false;
  bool post_lut_blending = false;
  int last_lut_zone = -2;
  float last_lut_day = -1.0f;
  float last_lut_night = -1.0f;
  if (has_tod) {
    has_fh2_lut = !tod_system.zones.luts.empty() || has_non_identity_lut(tod_system.zones.fallback_day) ||
                  has_non_identity_lut(tod_system.zones.fallback_night);
    if (has_fh2_lut && renderer.post()) {
      const auto& sp0 = backend->manifest().default_spawn;
      const int z0 = tod_system.zones.find_zone(sp0[0], sp0[2]);
      target_post_lut = world::ColorLut16::blend(tod_system.zones.day_lut_for(z0), tod_system.zones.night_lut_for(z0),
                                                 tod_state.day_color_grade, tod_state.night_color_grade);
      lut_blender.snap(target_post_lut);
      renderer.set_post_lut(lut_blender.current.rgba);
      have_uploaded_fh2_lut = true;
      last_lut_zone = z0;
      last_lut_day = tod_state.day_color_grade;
      last_lut_night = tod_state.night_color_grade;
    }
  } else if (!is_third_party) {
    has_track_lut = try_load_track_lut_from_vfs(vfs, backend->manifest(), track_lut);
    if (has_track_lut && renderer.post()) {
      renderer.set_post_lut(track_lut.rgba);
    }
  }
  const auto& active_gfx = renderer.graphics_settings();
  std::printf("[%s] gpu: %s (%ux MSAA, backend=%s, csm=%ux%u, post=%d ssao=%s bloom=%d lut=%d, sscs=%s, aa=%s)\n",
              badge.c_str(), renderer.device_name().c_str(), renderer.samples(),
              renderer.active_backend_label().c_str(), ropts.shadow.size, ropts.shadow.cascades,
              renderer.post() ? 1 : 0, ssao_quality_label(active_gfx.ssao), ropts.post.bloom ? 1 : 0,
              (has_fh2_lut || has_track_lut) ? 1 : 0, modern::contact_shadows_name(active_gfx.contact_shadows),
              aa_mode_label(active_gfx.aa));

  SceneHost gpu_host(renderer);
  if (!gpu_host.init(err) || !gpu_host.upload_sky_dome(sky_sample, err)) {
    std::fprintf(stderr, "carview(%s): SceneHost init failed: %s\n", game_id.c_str(), err.c_str());
    return 1;
  }
  if (showroom_mode) {
    const std::string room_lo = lower_ascii(showroom_room);
    const bool is_indoor_showroom = (room_lo == "uiautoshow" || room_lo == "uiworkshop" ||
                                     room_lo == "uipaintshop" || room_lo == "uiwhite" ||
                                     room_lo == "uilivery" || room_lo == "uiupgrades");
    if (is_indoor_showroom) {
      gpu_host.set_showroom_interior(true);
    }
  }
  if (renderer.post() && ((has_tod && has_fh2_lut) || (!has_tod && has_track_lut))) {
    gpu_host.set_external_post_lut_active(true);
  }
  if (has_tod) {
    gpu_host.set_moon_phase(tod_clock.moon_phase());
  }
  if (is_fh2 && !showroom_mode) {
    std::vector<uint8_t> day_dds, night_dds;
    std::vector<uint8_t> day_lut, night_lut;
    if (vfs.read_file("Media/Tracks/Anthem/ColorGradingLookup.dds", day_dds, nullptr) ||
        vfs.read_file("media/tracks/anthem/colorgradinglookup.dds", day_dds, nullptr)) {
      if (!world::parse_dds_3d_lut_rgba16(day_dds, day_lut)) day_lut.clear();
    }
    if (vfs.read_file("Media/Tracks/Anthem/ColorGradingLookup_Night.dds", night_dds, nullptr) ||
        vfs.read_file("media/tracks/anthem/colorgradinglookup_night.dds", night_dds, nullptr)) {
      if (!world::parse_dds_3d_lut_rgba16(night_dds, night_lut)) night_lut.clear();
    }
    if (!day_lut.empty() || !night_lut.empty()) {
      gpu_host.set_disc_color_luts(day_lut, night_lut);
      std::printf("[FH2] disc-lut: day=%d night=%d\n", day_lut.empty() ? 0 : 1, night_lut.empty() ? 0 : 1);
    }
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

  const std::string mode_lo = lower_ascii(cfg.game_mode);
  std::string requested_car = cfg.car;
  if (is_fh2 && requested_car.empty()) {
    if (mode_lo == "intro") {
      for (const char* cover_cand : {"LAM_Huracan_15", "LAM_Huracan_14"}) {
        if (vfs.exists("media/cars/" + lower_ascii(cover_cand) + ".zip")) {
          requested_car = cover_cand;
          break;
        }
      }
    } else if (mode_lo == "fnf") {
      for (const char* fnf_cand : {"DOD_ChargerRT_70_FnF", "TOY_Supra_98_FnF", "NIS_GTR_12_FnF",
                                   "PLY_RoadRunner_70_FnF", "LAM_Huracan_15", "LAM_Huracan_14"}) {
        if (vfs.exists("media/cars/" + lower_ascii(fnf_cand) + ".zip")) {
          requested_car = fnf_cand;
          break;
        }
      }
    }
  }

  LoadedCarStats car_stats{};
  size_t player_asset_idx = 0;
  if (is_third_party) {
    std::string chosen_car = requested_car.empty() ? default_car : requested_car;
    if (const auto* found = catalog->find_car_by_media(chosen_car)) {
      chosen_car = found->media_name;
    }
    const std::array<float, 3> init_proc_paint =
        resolve_oem_paint_for_car(catalog.get(), chosen_car, mat_profile.default_hero_paint);
    if (!gpu_host.upload_procedural_car(chosen_car, init_proc_paint, car_stats, player_asset_idx, err)) {
      std::fprintf(stderr, "carview(%s): procedural car GPU upload failed: %s\n", game_id.c_str(), err.c_str());
      return 1;
    }
  } else {
    if (!gpu_host.load_and_upload_car(vfs, *catalog, requested_car, default_car, mat_profile, car_stats,
                                      player_asset_idx, err, /*prefer_slod=*/autovista_active)) {
      std::fprintf(stderr, "carview(%s): car GPU upload failed: %s\n", game_id.c_str(), err.c_str());
      return 1;
    }
  }
  std::printf("[%s] car-gpu: media=%s member=%s fmt=v%u tex=%s(%ux%u,xds=%d) body_tris=%zu wheel_tris=%zu(real=%d) "
              "brake_tris=%zu(real=%d) slod=%d panels=H:%d/DL:%d/DR:%d/T:%d\n",
              badge.c_str(), car_stats.media_name.c_str(), car_stats.carbin_member.c_str(), car_stats.format_version,
              car_stats.texture_member.empty() ? "fallback" : car_stats.texture_member.c_str(), car_stats.tex_width,
              car_stats.tex_height, car_stats.has_real_xds_texture ? 1 : 0, car_stats.body_triangles,
              car_stats.wheel_triangles, car_stats.has_real_wheel_mesh ? 1 : 0, car_stats.brake_triangles,
              car_stats.has_real_brake_mesh ? 1 : 0, car_stats.is_slod ? 1 : 0, car_stats.has_hood_mesh ? 1 : 0,
              car_stats.has_door_left_mesh ? 1 : 0, car_stats.has_door_right_mesh ? 1 : 0,
              car_stats.has_trunk_mesh ? 1 : 0);

  // Optional 1,000-layer vinyl livery compositor bake (--livery <motorsport|horizon|gulf|file>, ARCH-27 / FM3-30).
  bool has_livery_base_paint = false;
  std::array<float, 3> livery_base_paint =
      resolve_oem_paint_for_car(catalog.get(), car_stats.media_name, mat_profile.default_hero_paint);
  if (!cfg.livery_preset.empty()) {
    cars::livery::LiveryDocument ldoc;
    bool loaded_doc = false;
    if (fs::exists(cfg.livery_preset)) {
      std::ifstream lf(cfg.livery_preset);
      if (lf) {
        std::string txt((std::istreambuf_iterator<char>(lf)), std::istreambuf_iterator<char>());
        loaded_doc = cars::LiveryCompositor::parse_livery(txt, ldoc, nullptr);
      }
    }
    if (!loaded_doc) {
      ldoc = cars::LiveryCompositor::make_preset_livery(cfg.livery_preset);
      loaded_doc = true;
    }
    if (loaded_doc) {
      cars::LiveryCompositor comp;
      cars::LiveryCanvas canvas;
      if (comp.composite(ldoc, 1024u, canvas, /*apply_seam_bleed=*/true, /*full_uv_mode=*/true)) {
        std::string lerr;
        if (gpu_host.set_car_livery_rgba(player_asset_idx, canvas.rgba, canvas.width, canvas.height, lerr)) {
          has_livery_base_paint = true;
          livery_base_paint = ldoc.base_paint_rgb;
          std::printf("[%s] livery: %s layers=%u %ux%u (%.2fms)\n", badge.c_str(), ldoc.name.c_str(),
                      canvas.layers_composited, canvas.width, canvas.height, canvas.compose_ms);
        }
      }
    }
  }

  // Discover playable car media names up front for diverse multi-car grids, traffic/drivatars, and hot-swap ([ / ]).
  std::vector<std::string> swappable_cars;
  if (is_third_party) {
    for (const auto& c : catalog->cars()) {
      if (!c.media_name.empty() && lower_ascii(c.media_name) != "null") {
        swappable_cars.push_back(c.media_name);
      }
    }
  } else if (is_fm4) {
    swappable_cars = fm4_mod.discover_cars(vfs);
  } else {
    for (const auto& f : vfs.list_files("media/cars")) {
      const std::string fl = lower_ascii(f);
      if (ends_with_ci(fl, ".zip") && fl.find("null") == std::string::npos) {
        const auto slash = f.find_last_of('/');
        const auto dot = f.find_last_of('.');
        if (slash != std::string::npos && dot != std::string::npos && dot > slash + 1) {
          const std::string stem = f.substr(slash + 1, dot - slash - 1);
          if (!stem.empty() && lower_ascii(stem) != "null") {
            swappable_cars.push_back(stem);
          }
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

  Ui4GpuBridge ui_bridge;
  DigitalGaugeRttHost gauge_host;
  if (gauge_host.load_from_vfs(vfs, {}, nullptr)) {
    std::printf("[%s] ui4-gauge: loaded %s (%s)\n", badge.c_str(), gauge_host.archive_vpath().c_str(),
                gauge_host.scene_stem().c_str());
  }

  MultiGameUi4Host ui4_host;
  ui4_host.set_screen(parse_multi_game_ui_screen(cfg.ui_screen));

  // Wire FH2's real retail Media/UI.zip + Media/ui/Textures.zip + Media/StringTables/ into
  // carview's SceneDraw / SceneScreen / SceneTimeline / HudScreen retail Anark UI4 runtime.
  std::shared_ptr<Fh2RetailUiBridge> fh2_retail_ui;
  if (is_fh2) {
    fh2_retail_ui = install_fh2_retail_ui_vfs(vfs, loc);
  }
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

  // 5. Build 1-car showroom or multi-car (up to 16) race grid with RaceDirector + UnifiedSplineAiBrain + Consumables!
  bool ai_count_explicit = false;
  for (const auto& a : cfg.args) {
    if (a == "--ai-count") {
      ai_count_explicit = true;
      break;
    }
  }
  int effective_ai_count = std::clamp(cfg.ai_count, 0, 15);
  if (is_fh2 && !showroom_mode && mode_lo == "championship" && !ai_count_explicit) {
    effective_ai_count = 7;  // Default 8-car Championship grid (player + 7 distinct multi-model AI rivals)
  }
  size_t total_cars = showroom_mode ? 1u : (1u + size_t(effective_ai_count));
  std::vector<size_t> car_asset_indices(total_cars, player_asset_idx);
  std::vector<std::string> car_media_names(total_cars, car_stats.media_name);
  if (!showroom_mode && total_cars > 1 && !swappable_cars.empty()) {
    const size_t max_rivals = std::min(total_cars - 1u, is_fm4 ? size_t(11) : size_t(7));
    const std::string player_media_lo = lower_ascii(car_stats.media_name);
    const auto* player_cat = catalog->find_car_by_media(car_stats.media_name);
    const int32_t player_class = player_cat ? player_cat->class_id : 0;

    std::vector<std::string> same_class_pool;
    std::vector<std::string> near_class_pool;
    std::vector<std::string> any_pool;
    for (const auto& cname : swappable_cars) {
      const std::string clo = lower_ascii(cname);
      if (clo.empty() || clo == "null" || clo == player_media_lo) continue;
      if (player_class > 0) {
        if (const auto* cc = catalog->find_car_by_media(cname); cc && cc->class_id > 0) {
          if (cc->class_id == player_class) {
            same_class_pool.push_back(cname);
            continue;
          }
          if (std::abs(cc->class_id - player_class) <= 1) {
            near_class_pool.push_back(cname);
            continue;
          }
        }
      }
      any_pool.push_back(cname);
    }

    std::vector<std::string> rival_candidates;
    const size_t cand_limit = max_rivals * 3u;
    auto append_spaced = [&](const std::vector<std::string>& pool) {
      if (pool.empty() || rival_candidates.size() >= cand_limit) return;
      const size_t want = std::min(pool.size(), cand_limit - rival_candidates.size());
      const size_t stride = std::max<size_t>(1, pool.size() / std::max<size_t>(1, want));
      for (size_t k = 0; k < pool.size() && rival_candidates.size() < cand_limit; k += stride) {
        rival_candidates.push_back(pool[k]);
      }
    };
    append_spaced(same_class_pool);
    append_spaced(near_class_pool);
    append_spaced(any_pool);

    std::vector<size_t> rival_assets;
    std::vector<std::string> rival_media_names;
    rival_assets.reserve(max_rivals);
    rival_media_names.reserve(max_rivals);
    for (const auto& cname : rival_candidates) {
      if (rival_assets.size() >= max_rivals) break;
      LoadedCarStats rival_stats{};
      size_t rival_idx = player_asset_idx;
      std::string rival_err;
      const size_t paint_slot = rival_assets.size() + 1u;
      const std::array<float, 3> rival_paint =
          resolve_oem_paint_for_car(catalog.get(), cname, kGridPaints[paint_slot % kGridPaints.size()]);
      const bool ok = is_third_party
                          ? gpu_host.upload_procedural_car(cname, rival_paint, rival_stats, rival_idx, rival_err)
                          : gpu_host.load_and_upload_car(vfs, *catalog, cname, default_car, mat_profile, rival_stats,
                                                         rival_idx, rival_err);
      if (!ok || rival_idx == player_asset_idx) continue;
      if (std::find(rival_assets.begin(), rival_assets.end(), rival_idx) != rival_assets.end()) continue;
      rival_assets.push_back(rival_idx);
      rival_media_names.push_back(rival_stats.media_name.empty() ? cname : rival_stats.media_name);
    }
    for (size_t i = 1; i < total_cars; ++i) {
      if (!rival_assets.empty()) {
        const size_t slot = (i - 1u) % rival_assets.size();
        car_asset_indices[i] = rival_assets[slot];
        car_media_names[i] = rival_media_names[slot];
      }
    }
    std::vector<size_t> unique_models;
    for (size_t idx : car_asset_indices) {
      if (std::find(unique_models.begin(), unique_models.end(), idx) == unique_models.end()) {
        unique_models.push_back(idx);
      }
    }
    std::printf("[%s] grid-cars: loaded=%zu distinct models\n", badge.c_str(), unique_models.size());
  }

  WaveDVehicleBuildDetails player_build_det{};
  drive::CarParams base_params = build_vehicle_params_from_catalog_detailed(
      catalog.get(), vfs, car_stats.media_name, nullptr, nullptr, handling_policy.substep_hz, badge, &player_build_det);
  double player_offroad_power = player_build_det.offroad_power;
  double player_offroad_front_grip = player_build_det.offroad_front_grip;
  double player_offroad_rear_grip = player_build_det.offroad_rear_grip;
  shift::games::fh2::Fh2RetailProfileMirror fh2_retail_mirror;
  bool have_fh2_retail_mirror = false;
  if (is_fh2) init_fh2_parity_runtime(vfs, nullptr, "EN");
  if (is_fh2 && !cfg.import_dir.empty()) {
    std::string imp_err;
    if (shift::games::fh2::import_fh2_retail_profile(cfg.import_dir, fh2_retail_mirror, &imp_err)) {
      have_fh2_retail_mirror = true;
      if (fh2_retail_mirror.active_car_upgrades.valid)
        apply_fh2_profile_upgrades(fh2_retail_mirror.active_car_upgrades, base_params);
      std::printf("[FH2] imported retail profile from %s (cr=%lld, cars=%zu, perks=%zu, mass=%.1fkg, tq=%.1fNm)\n",
                  cfg.import_dir.string().c_str(), static_cast<long long>(fh2_retail_mirror.save.credits),
                  fh2_retail_mirror.save.garage.cars.size(), fh2_retail_mirror.unlocked_perks.size(), base_params.mass,
                  base_params.torque_scale);
    } else {
      std::fprintf(stderr, "[FH2] retail profile import warning: %s\n", imp_err.c_str());
    }
  }
  drive::CarParams player_stock_params = base_params;
  sync_tuning_defaults_from_car_params(player_stock_params, tuning);
  if (is_fh2 || is_fm3 || is_fm4) {
    drive::apply_motorsport_tuning_to_params(tuning, base_params);
  }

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
    configure_race_director_checkpoints(director, *racing_line, /*is_cross_country=*/false);
    grid = director.build_starting_grid(total_cars, /*row_spacing_m=*/7.5, /*lateral_offset_m=*/2.1);
    // Start player mid-pack so Chase camera frames rival cars ahead AND Cockpit/Hood/Bumper
    // Rearview Mirror RTT clearly frames trailing rival cars directly behind!
    if (total_cars > 2) {
      std::reverse(grid.begin(), grid.end());
      std::swap(grid[0], grid[total_cars / 2]);
    } else if (total_cars == 2) {
      std::reverse(grid.begin(), grid.end());
    }
  } else {
    race::GridSlotPose g{};
    const auto& m = backend->manifest();
    g.x = cfg.have_spawn ? cfg.spawn[0] : double(m.default_spawn[0]);
    g.z = cfg.have_spawn ? cfg.spawn[2] : double(m.default_spawn[2]);
    g.heading_rad = cfg.have_spawn ? cfg.spawn[3] : double(m.default_heading_rad);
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

  std::vector<std::unique_ptr<drive::Vehicle>> vehicles;
  std::vector<std::array<float, 3>> car_half_extents(total_cars, player_build_det.half_extents);
  std::vector<double> car_offroad_front_grip(total_cars, 1.0);
  std::vector<double> car_offroad_rear_grip(total_cars, 1.0);
  std::vector<double> car_offroad_power(total_cars, 1.0);
  std::vector<drive::Vehicle::DamageMods> car_sim_damage(total_cars);
  std::vector<drive::ConsumablesState> consumables(total_cars);
  std::vector<drive::PitStopController> pit_ctrls(total_cars);
  std::vector<std::unique_ptr<race::UnifiedSplineAiBrain>> brains;
  std::vector<std::array<float, 3>> car_paints(total_cars);
  std::vector<VehicleVisualEffectsState> field_fx(total_cars);

  // Load real Media/Physics/surfaceTypes.xml or FH2 off-road surface physics table (FM3-14, FH2-16).
  drive::SurfacePhysicsTable surface_table =
      is_fh2 ? drive::SurfacePhysicsTable::make_fh2_offroad_defaults() : drive::SurfacePhysicsTable::make_fm3_defaults();
  if (is_fm3 || is_fm4 || is_fh2) {
    std::vector<uint8_t> surf_xml;
    if (vfs.read_file("media/physics/surfacetypes.xml", surf_xml, nullptr)) {
      drive::SurfacePhysicsTable parsed_surf;
      if (drive::parse_surface_types_xml(
              std::string_view(reinterpret_cast<const char*>(surf_xml.data()), surf_xml.size()), parsed_surf,
              nullptr) &&
          parsed_surf.size() > 0) {
        surface_table = std::move(parsed_surf);
        std::printf("[%s] surfaces: parsed Media/Physics/surfaceTypes.xml (%zu entries)\n", badge.c_str(),
                    surface_table.size());
      }
    }
  }
  float player_offroad_intensity = 0.0f;
  uint8_t player_audio_surface = 0u;

  const bool is_multiclass_mode = (lower_ascii(cfg.game_mode) == "multiclass");
  std::vector<int> grid_class_tiers(total_cars, 0);
  if (is_multiclass_mode && total_cars > 1) {
    for (size_t i = 0; i < total_cars; ++i) {
      // Split grid between faster LMP1 prototypes (tier 3) and GT2 sports cars (tier 1) for blue-flag passing.
      grid_class_tiers[i] = (i % 2 == 0) ? 3 : 1;
    }
  }

  uint64_t uploaded_world_gen = backend->visual_generation();
  for (size_t i = 0; i < total_cars; ++i) {
    drive::CarParams veh_params = base_params;
    if (i == 0) {
      car_paints[i] = has_livery_base_paint ? livery_base_paint
                                            : resolve_oem_paint_for_car(catalog.get(), car_stats.media_name,
                                                                        mat_profile.default_hero_paint);
      car_half_extents[i] = player_build_det.half_extents;
      car_offroad_front_grip[i] = player_offroad_front_grip;
      car_offroad_rear_grip[i] = player_offroad_rear_grip;
      car_offroad_power[i] = player_offroad_power;
    } else {
      car_paints[i] = resolve_oem_paint_for_car(catalog.get(), car_media_names[i],
                                                kGridPaints[i % kGridPaints.size()]);
      WaveDVehicleBuildDetails rdet{};
      veh_params = build_vehicle_params_from_catalog_detailed(catalog.get(), vfs, car_media_names[i], nullptr, nullptr,
                                                              handling_policy.substep_hz, badge, &rdet);
      car_half_extents[i] = rdet.half_extents;
      car_offroad_front_grip[i] = rdet.offroad_front_grip;
      car_offroad_rear_grip[i] = rdet.offroad_rear_grip;
      car_offroad_power[i] = rdet.offroad_power;
    }
    double gy = grid[i].y;
    double hit_y = 0.0;
    if (backend->collision().sample_height(grid[i].x, grid[i].z, hit_y)) gy = hit_y;

    auto veh = std::make_unique<drive::Vehicle>(veh_params);
    veh->reset(drive::Vec3{grid[i].x, gy + 0.18, grid[i].z}, grid[i].heading_rad);
    veh->settle_on_ground(*ground);
    if (showroom_mode && i == 0) {
      const drive::Vec3 sp_settled = veh->position();
      showroom_cam.set_anchor(float(sp_settled.x), float(gy), float(sp_settled.z));
      std::printf("[%s] showroom: room=%s car=%s paint=(%.2f,%.2f,%.2f)\n", badge.c_str(), showroom_room.c_str(),
                  car_stats.media_name.c_str(), car_paints[0][0], car_paints[0][1], car_paints[0][2]);
    }
    drive::init_consumables(consumables[i], veh_params, tuning, 55.0);
    vehicles.push_back(std::move(veh));

    if (racing_line) {
      race::AiDriverProfile prof{};
      prof.skill = (i == 0) ? 0.96 : std::clamp(0.84 + double(i % 4) * 0.04, 0.78, 0.98);
      prof.preferred_lane = (i % 2 == 0) ? -0.22 : 0.22;
      if (is_multiclass_mode && total_cars > 1) {
        prof.race_class_tier = grid_class_tiers[i];
        prof.class_pace_scale = (prof.race_class_tier >= 3) ? 1.06 : 0.78;
        prof.yield_under_blue_flag = true;
      }
      auto brain = std::make_unique<race::UnifiedSplineAiBrain>(*racing_line, prof);
      brain->configure_for_vehicle(vehicles[i]->params());
      if (is_multiclass_mode && total_cars > 1) {
        brain->set_field_class_tiers(grid_class_tiers);
      }
      brains.push_back(std::move(brain));
    }
  }
  if (is_multiclass_mode && total_cars > 1) {
    std::printf("[%s] multiclass-ai: enabled (LMP1 tier=3 vs GT2 tier=1, blue-flag passing active, cars=%zu)\n",
                badge.c_str(), total_cars);
  }

  TelemetryPage tel_page = static_cast<TelemetryPage>(cfg.telemetry_page);
  const std::string gpu_label = renderer.device_name();
  ui::List ui_list;

  // Live tyre skidmarks + particle VFX systems (ARCH-22).
  world::ParticleLibrary vfx_lib;
  if (!media_dir.empty()) {
    std::string vfx_err;
    if (!vfx_lib.load(media_dir, world_dir, &vfx_err) && !vfx_err.empty()) {
      std::fprintf(stderr, "[%s] vfx-lib load warning: %s\n", badge.c_str(), vfx_err.c_str());
    }
  }
  populate_procedural_vfx_library(vfx_lib);
  world::ParticleSystem particle_sys;
  particle_sys.set_library(&vfx_lib);
  if (vfx_lib.xds_count() > 0) {
    std::string atlas_err;
    if (gpu_host.init_particle_atlas(&vfx_lib, atlas_err)) {
      std::printf("[%s] vfx-atlas: effects=%zu xds=%zu emitters=%zu smash_fx=%zu\n", badge.c_str(),
                  vfx_lib.effects().size(), vfx_lib.xds_count(), vfx_lib.world_emitters().size(),
                  vfx_lib.smashable_effects().size());
    } else if (!atlas_err.empty()) {
      std::fprintf(stderr, "[%s] vfx-atlas init warning: %s\n", badge.c_str(), atlas_err.c_str());
    }
  }
  world::SkidMarkSystem skid_sys;
  world::SmashableWorld smash_world;
  bool smash_world_loaded = false;
  if ((is_fh2 || game_id == "fh1") && !showroom_mode && !media_dir.empty() && !world_dir.empty()) {
    std::string smash_err;
    smash_world.set_active_route(0);
    ingest_world_coll_obj_lights(&gpu_host, world_dir);
    if (smash_world.load(media_dir, world_dir, &smash_err)) {
      smash_world_loaded = true;
      std::printf("[%s] smashables: defs=%zu placed=%zu unique=%zu barriers=%zu debris_models=%zu\n", badge.c_str(),
                  smash_world.definitions().definitions.size(), smash_world.placed_prop_count(),
                  smash_world.unique_prop_count(), smash_world.solid_barrier_count(),
                  smash_world.loaded_debris_model_count());
    } else if (!smash_err.empty()) {
      std::fprintf(stderr, "[%s] smashables load warning: %s\n", badge.c_str(), smash_err.c_str());
    }
  }

  // Real AnimatedWorldSystem (Spectators.zip 2048x2048 crowds + animatedobjects.zip).
  world::AnimatedWorldSystem anim_world;
  struct ClearAnimGroundGuard {
    ~ClearAnimGroundGuard() { world::AnimatedWorldSystem::clear_last_ground(nullptr); }
  } clear_anim_ground_guard;
  bool anim_world_loaded = false;
  bool spectator_atlas_ready = false;
  if (!showroom_mode && !media_dir.empty()) {
    std::string anim_err;
    const world::TrackPostConfig anim_post_cfg = has_tod ? tod_system.post_config : world::TrackPostConfig{};
    if (anim_world.init(media_dir, anim_post_cfg, &anim_err, world_dir)) {
      anim_world_loaded = true;
      if (anim_world.catalog().has_3d_spectators() && !anim_world.catalog().atlas_rgba.empty()) {
        std::string spec_err;
        spectator_atlas_ready = gpu_host.init_spectator_atlas(anim_world.catalog(), spec_err);
        if (!spectator_atlas_ready && !spec_err.empty()) {
          std::fprintf(stderr, "[%s] spectator-atlas init warning: %s\n", badge.c_str(), spec_err.c_str());
        }
      }
      std::printf("[%s] world-anim: spec_assets=%zu sit_assets=%zu anim_clips=%zu pgeos=%zu crowds=%zu atlas=%d\n",
                  badge.c_str(), anim_world.catalog().assets.size(), anim_world.catalog().sit_assets.size(),
                  anim_world.catalog().anim_clips.size(), anim_world.catalog().pgeo_objects.size(),
                  anim_world.crowds().size(), spectator_atlas_ready ? 1 : 0);
    }
  }

  double vfx_time = 0.0;
  std::array<double, 8> prev_vfx_throttle{};
  std::array<int, 8> prev_vfx_gear{1, 1, 1, 1, 1, 1, 1, 1};
  std::array<float, 8> vfx_backfire_cd{};
  float player_wall_spark_cd = 0.0f;
  std::vector<world::SmashEvent> smash_events;
  std::vector<uint8_t> prev_board_smashed;
  std::vector<size_t> traffic_asset_indices;
  std::vector<size_t> drivatar_asset_indices;
  std::vector<std::string> traffic_asset_media;
  std::vector<std::string> drivatar_asset_media;
  Fh2RoadAiSystem fh2_road_ai;
  std::vector<Fh2SpeedTrapInstance> fh2_speed_traps;
  std::vector<BoardDebrisParticle> board_debris;
  uint64_t debris_rng_state = 0x534D415348424F44ULL;
  float speed_trap_flash_timer = 0.0f;
  float speed_trap_banner_timer = 0.0f;
  double speed_trap_banner_kmh = 0.0;
  bool speed_trap_banner_pb = true;
  bool speed_trap_banner_is_zone = false;
  std::string speed_trap_banner_name;
  float board_toast_timer = 0.0f;
  std::string board_toast_title;
  std::string board_toast_detail;
  Fh2SkillChainTracker fh2_skill_chain;
  float fast_travel_banner_timer = 0.0f;
  std::string fast_travel_banner_title;
  std::string fast_travel_banner_detail;
  float radio_toast_timer = 0.0f;
  std::string last_radio_label;
  std::string radio_toast_station;
  std::string radio_toast_track;
  double prev_player_rpm = 0.0;
  bool have_prev_player_rpm = false;
  double player_rpm_rate = 0.0;
  uint32_t prev_player_lap = 1u;
  double prev_player_lap_s = 0.0;
  double player_last_lap_s = 0.0;
  bool controls_return_to_shell = false;

  // Title-scoped career, showcase & race mode sessions (FH2 Open-World/Showcases, FM3 Motorsport, FM4 World Tour/Rivals).
  std::unique_ptr<shift::games::fh2::Fh2OpenWorldSession> fh2_session;
  std::unique_ptr<shift::games::fm3::Fm3MotorsportSession> fm3_session;
  std::unique_ptr<shift::games::fm4::Fm4CareerSession> fm4_career;
  fs::path fm4_save_path;
  shift::games::fh2::Fh2ShowcaseDirector showcase_dir;
  std::set<int> fh2_completed_showcases;
  auto sync_showcase_pgeo_model = [&](std::string_view hint = {}) {
    if (!is_fh2 || showroom_mode) return;
    if (!showcase_dir.active()) {
      gpu_host.clear_showcase_pgeo_model();
      return;
    }
    const auto* ev = showcase_dir.active_event();
    const std::string slug = ev ? lower_ascii(ev->slug) : lower_ascii(hint);
    const std::string title = ev ? lower_ascii(ev->title) : std::string();
    const std::string rival = ev ? lower_ascii(ev->rival_vehicle) : std::string();
    const std::string h = lower_ascii(hint);
    auto has_kw = [&](std::string_view needle) {
      return slug.find(needle) != std::string::npos || title.find(needle) != std::string::npos ||
             rival.find(needle) != std::string::npos || h.find(needle) != std::string::npos;
    };
    std::vector<std::string> candidates;
    auto push_unique = [&](std::string_view stem) {
      if (stem.empty()) return;
      const std::string lo = lower_ascii(stem);
      for (const auto& existing : candidates) {
        if (lower_ascii(existing) == lo) return;
      }
      candidates.emplace_back(stem);
    };
    if (ev && !ev->pgeo_stem.empty()) {
      push_unique(ev->pgeo_stem);
    }
    if (has_kw("train") || has_kw("scotsman")) {
      for (const char* s : {"Anim_WBTrain", "CutScene_VintageTrain", "Red_Arrows"}) push_unique(s);
    } else if (has_kw("heli") || has_kw("chopper")) {
      for (const char* s : {"ANIM_Attack_Helicopter_Showcase", "ANIM_Showcase_Event_Helicopter_Race", "Red_Arrows"})
        push_unique(s);
    } else if (has_kw("cargo") || has_kw("c-130") || has_kw("c130") || has_kw("plane")) {
      for (const char* s :
           {"Anim_Cargo_Plane_Showcase", "ANIM_Exhib_PlaneFlyover_001", "ANIM_Showcase_Event_P51_Mustang_2", "Red_Arrows"})
        push_unique(s);
    } else if (has_kw("crop") || has_kw("duster") || has_kw("biplane")) {
      for (const char* s : {"ANIM_Crop_Duster_Showcase", "ANIM_Showcase_Event_Biplane_Race", "Red_Arrows"})
        push_unique(s);
    } else if (has_kw("balloon") || has_kw("airship") || has_kw("blimp") || has_kw("dirigible")) {
      for (const char* s : {"ANIM_Showcase_Event_Balloon_Race", "VEH_SC_AIRCRAFT_HotAirBalloon_A", "Red_Arrows"})
        push_unique(s);
    } else if (has_kw("boat") || has_kw("coastal")) {
      for (const char* s : {"ANIM_Attack_Helicopter_Showcase", "Red_Arrows"}) push_unique(s);
    } else {
      for (const char* s : {"Red_Arrows", "ANIM_Showcase_Event_P51_Mustang_2"}) push_unique(s);
    }
    std::string last_err;
    for (const auto& stem : candidates) {
      std::string sc_err;
      if (gpu_host.load_showcase_pgeo_model(vfs, stem, sc_err)) {
        std::printf("[FH2] showcase-pgeo: loaded '%s' for showcase '%s'\n", stem.c_str(),
                    ev ? ev->slug.c_str() : std::string(hint).c_str());
        return;
      }
      if (!sc_err.empty()) last_err = stem + ": " + sc_err;
    }
    if (!last_err.empty()) {
      std::fprintf(stderr, "[FH2] showcase-pgeo: all candidates failed (%s)\n", last_err.c_str());
    }
    gpu_host.clear_showcase_pgeo_model();
  };
  std::array<float, 3> festival_anchor{0.0f, 0.0f, 0.0f};
  float festival_anchor_heading = 0.0f;
  bool has_festival_anchor = false;
  bool fh2_map_waypoint_active = false;
  std::array<double, 3> fh2_map_waypoint_pos{0.0, 0.0, 0.0};

  // FH2 Wave 3 Live Playable Mode States (Opening Sequence, Championship, Bucket List, H2H, Car Meet, Barn Finds, FnF).
  bool fh2_intro_active = false;
  bool fh2_intro_picker_opened = false;
  double fh2_intro_driven_m = 0.0;
  drive::Vec3 fh2_intro_last_pos{};
  bool fh2_intro_has_last_pos = false;
  bool fh2_champ_stage_awarded = false;
  bool fh2_champ_next_stage_ready = false;
  int fh2_champ_last_completed_stage = 0;
  bool fh2_bl_was_active = false;
  int fh2_bl_active_id = 0;
  double fh2_bl_peak_kmh = 0.0;
  size_t prev_car_challenges_completed = 0u;
  std::vector<shift::games::fh2::Fh2BarnState> prev_barn_states;
  Fh2HeadToHeadDuel fh2_h2h;
  size_t fh2_h2h_rival_asset_idx = 0;
  std::array<float, 3> fh2_h2h_rival_paint{0.92f, 0.14f, 0.62f};
  std::array<float, 3> fh2_h2h_rival_extents{0.95f, 0.68f, 2.25f};
  drive::Vehicle::DamageMods fh2_h2h_rival_sim_damage{};
  struct Fh2LiveShowdownState {
    bool active = false;
    size_t opponent_idx = 0;
    std::string opponent_name;
    std::array<double, 3> start_pos{};
    std::array<double, 3> finish_pos{};
    float finish_heading_rad = 0.0f;
    double distance_m = 804.67;
    double elapsed_s = 0.0;
  } fh2_showdown;
  struct Fh2CarMeetShowcaseCar {
    drive::Vec3 position{};
    drive::Quat orientation{};
    size_t asset_index = 0;
    std::array<float, 3> paint{0.85f, 0.14f, 0.14f};
  };
  std::vector<Fh2CarMeetShowcaseCar> fh2_car_meet_cars;
  bool fh2_car_meet_active = false;
  bool fh2_fnf_active = false;
  int fh2_fnf_event_idx = 0;
  bool fh2_fnf_has_finish = false;
  std::array<double, 3> fh2_fnf_finish_pos{};

  auto populate_fh2_speed_traps = [&]() {
    fh2_speed_traps.clear();
    if (!is_fh2 || showroom_mode || !fh2_session) return;
    const traffic::Roads* roads_ptr =
        fh2_session->navigation().ready() ? &fh2_session->navigation().roads() : nullptr;
    const auto* st = fh2_session->collectibles().speed_tracker();

    for (const auto& t : fh2_session->catalog().speed_activities.traps) {
      Fh2SpeedTrapInstance inst{};
      inst.id = t.id;
      inst.name = t.display_name.empty() ? "SPEED TRAP" : t.display_name;
      inst.road_center = t.gate.center;
      double gdx = t.gate.right[0] - t.gate.left[0];
      double gdz = t.gate.right[2] - t.gate.left[2];
      double glen = std::hypot(gdx, gdz);
      double fx = 0.0, fz = 1.0;
      double rx = 1.0, rz = 0.0;
      if (glen > 0.5) {
        rx = gdx / glen;
        rz = gdz / glen;
        fx = -rz;
        fz = rx;
      } else if (roads_ptr && !roads_ptr->roads().empty()) {
        const auto hit = roads_ptr->nearest(t.gate.center[0], t.gate.center[2], false, 80.0);
        if (hit.road >= 0) {
          std::array<double, 2> tan{0.0, 1.0};
          (void)roads_ptr->point_at(hit.road, hit.s, nullptr, &tan);
          fx = tan[0];
          fz = tan[1];
          const auto rgt = traffic::right_of(fx, fz);
          rx = rgt[0];
          rz = rgt[1];
        }
      }
      const double gx = inst.road_center[0] + rx * 5.5;
      const double gz = inst.road_center[2] + rz * 5.5;
      double gy = inst.road_center[1];
      (void)backend->collision().sample_height(gx, gz, gy);
      inst.gantry_pos = {float(gx), float(gy), float(gz)};
      inst.yaw_rad = float(std::atan2(fx, fz));
      if (st) {
        const double best_mph = st->best_trap_mph(t.id);
        if (best_mph > 0.0) {
          inst.triggered = true;
          inst.best_kmh = best_mph * 1.609344;
        }
      }
      fh2_speed_traps.push_back(std::move(inst));
    }
  };

  auto sync_fh2_ocean_and_post_zone = [&](bool log_startup) {
    if (!is_fh2 || showroom_mode || vehicles.empty()) {
      gpu_host.set_regional_grading(RegionalGradingParams{});
      gpu_host.set_ocean_plane(false, -100.0f);
      return;
    }
    const drive::Vec3 ppos = vehicles[0]->position();
    const world::WorldPostGradingSample pz = backend->sample_post_zone(ppos.x, ppos.z);
    RegionalGradingParams rg{};
    rg.active = pz.matched;
    rg.tint_rgb = pz.tint_rgb;
    rg.fog_rgb = pz.fog_rgb;
    rg.fog_density = pz.fog_density;
    rg.warmth = pz.warmth;
    rg.saturation = pz.saturation;
    gpu_host.set_regional_grading(rg);

    // Calibrate the Mediterranean Sea cleanly near -0.6 m (safely below Nice Promenade des Anglais y≈4m,
    // Castelletto cliffs y≈15m, and Saint-Martin coastal hubs while staying clearly visible across the horizon).
    double player_gy = ppos.y;
    (void)backend->collision().sample_height(ppos.x, ppos.z, player_gy);
    double min_road_y = player_gy;
    for (const auto& t : fh2_road_ai.traffic()) {
      if (t.active) min_road_y = std::min(min_road_y, t.position.y);
    }
    for (const auto& dr : fh2_road_ai.drivatars()) {
      if (dr.active) min_road_y = std::min(min_road_y, dr.position.y);
    }
    const float sea_level_y = std::min(-0.6f, float(min_road_y) - 2.4f);
    gpu_host.set_ocean_plane(player_gy <= 15.0, sea_level_y, {0.04f, 0.24f, 0.42f});

    if (log_startup) {
      std::printf("[FH2] post-zones: loaded=%zu active=%s\n", backend->post_zone_count(),
                  (pz.matched && !pz.zone_name.empty()) ? pz.zone_name.c_str() : "default");
      std::printf("[FH2] ocean-plane: enabled sea_level_y=%.2fm (player_ground_y=%.2fm)\n", sea_level_y,
                  float(player_gy));
    }
  };

  auto spawn_board_splinter_burst = [&](const std::array<float, 3>& origin, const std::array<float, 3>& impact_vel,
                                        float ground_y) {
    carview::spawn_board_splinter_burst(board_debris, debris_rng_state, origin, impact_vel, ground_y);
  };

  const fs::path base_state_root = cfg.resolved_state_paths.root.has_parent_path()
                                       ? cfg.resolved_state_paths.root.parent_path().parent_path()
                                       : cfg.resolved_state_paths.root;
  if (!showroom_mode && is_fh2) {
    fh2_session = std::make_unique<shift::games::fh2::Fh2OpenWorldSession>();
    std::string serr;
    if (fh2_session->init(vfs, base_state_root, &serr)) {
      // Bind BVH collision ground-height sampler to Anthem.nav traffic & roaming drivatars.
      auto nav_ground_cb = [b = backend.get()](double x, double z, double /*y_hint*/, double& out_y) -> bool {
        return b->collision().sample_height(x, z, out_y);
      };
      if (auto* pop = fh2_session->navigation().traffic_population()) {
        pop->set_ground(nav_ground_cb);
      }
      if (auto* driv = fh2_session->navigation().drivatars()) {
        driv->set_ground(nav_ground_cb);
      }
      fh2_session->navigation().set_hour(cfg.hour);

      // Snap FH2 free-roam spawn onto a valid Anthem.nav road segment near the loaded world geometry
      // so the player starts on an open road with live AI traffic & roaming Drivatars immediately ahead.
      if (!cfg.have_spawn && !vehicles.empty() && !fh2_session->navigation().nav().ways.empty()) {
        const auto& nav = fh2_session->navigation().nav();
        const drive::Vec3 cur = vehicles[0]->position();
        double best_d2 = 1e18;
        double rx = cur.x, ry = cur.y, rz = cur.z, rhead = 0.0;
        bool found_road = false;
        for (size_t wi = 0; wi < nav.ways.size(); ++wi) {
          const auto& w = nav.ways[wi];
          if (w.node_count < 2) continue;
          for (uint32_t k = 0; k + 1 < w.node_count; ++k) {
            const uint32_t n0i = nav.way_node(uint32_t(wi), k);
            const uint32_t n1i = nav.way_node(uint32_t(wi), k + 1);
            if (n0i >= nav.nodes.size() || n1i >= nav.nodes.size()) continue;
            const auto& n0 = nav.nodes[n0i];
            const auto& n1 = nav.nodes[n1i];
            const double dx = double(n0.x) - cur.x;
            const double dz = double(n0.z) - cur.z;
            const double d2 = dx * dx + dz * dz;
            if (d2 >= best_d2 || d2 > 650.0 * 650.0) continue;
            double gy = double(n0.y);
            if (!backend->collision().sample_height(double(n0.x), double(n0.z), gy)) continue;
            // Skip road nodes underneath an overpass/plaza deck where the topmost surface is far above n0.y.
            if (std::fabs(double(n0.y)) > 0.01 && std::fabs(gy - double(n0.y)) > 4.0) continue;
            const double sdx = double(n1.x - n0.x);
            const double sdz = double(n1.z - n0.z);
            if (sdx * sdx + sdz * sdz < 4.0) continue;
            // Confirm flat 4-wheel open-sky ground continuity around this road node.
            bool flat_road_node = true;
            static constexpr std::array<std::array<double, 2>, 4> kRoadFootprint{{
                {-1.2, -1.2}, {1.2, -1.2}, {-1.2, 1.2}, {1.2, 1.2},
            }};
            for (const auto& off : kRoadFootprint) {
              double wy = 0.0;
              if (!backend->collision().sample_height(double(n0.x) + off[0], double(n0.z) + off[1], wy) ||
                  std::fabs(wy - gy) > 0.85) {
                flat_road_node = false;
                break;
              }
            }
            if (!flat_road_node) continue;
            best_d2 = d2;
            rx = double(n0.x);
            ry = gy;
            rz = double(n0.z);
            rhead = std::atan2(sdx, sdz);
            found_road = true;
          }
        }
        if (found_road) {
          vehicles[0]->reset(drive::Vec3{rx, ry + 0.18, rz}, rhead);
          vehicles[0]->settle_on_ground(*ground);
        }
        const drive::Vec3 p0 = vehicles[0]->position();
        const drive::Vec3 fwd0 = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
        const double h0 = std::atan2(fwd0.x, fwd0.z);
        const traffic::P3 tp0{float(p0.x), float(p0.y), float(p0.z)};
        (void)fh2_session->navigation().spawn_drivatar_ahead(tp0, h0, 16.0);
        (void)fh2_session->navigation().spawn_drivatar_ahead(tp0, h0, 34.0);
        for (int warm = 0; warm < 12; ++warm) {
          (void)fh2_session->navigation().step(0.1, double(warm) * 0.1, tp0, {0.0f, 0.0f, 0.0f}, h0, 0.0);
        }
      }

      prev_board_smashed = fh2_session->collectibles().board_smashed_flags();
      prev_barn_states.clear();
      for (const auto& bs : fh2_session->collectibles().barn_states()) {
        prev_barn_states.push_back(bs.state);
      }
      if (!car_stats.media_name.empty()) {
        (void)fh2_session->car_challenges().select_car_by_media(car_stats.media_name);
      }
      prev_car_challenges_completed = fh2_session->car_challenges().total_completed();

      const drive::Vec3 p_anch = vehicles[0]->position();
      const drive::Vec3 f_anch = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
      festival_anchor = {float(p_anch.x), float(p_anch.y), float(p_anch.z)};
      festival_anchor_heading = float(std::atan2(f_anch.x, f_anch.z));
      has_festival_anchor = true;

      const size_t sc_recs = showcase_dir.load_from_vfs(vfs);
      if (mode_lo == "showcase" || !cfg.showcase_name.empty()) {
        const std::string sc_target = cfg.showcase_name.empty() ? "jets" : cfg.showcase_name;
        if (!showcase_dir.start_showcase_by_name(sc_target, &festival_anchor, festival_anchor_heading)) {
          (void)showcase_dir.start_showcase(1, &festival_anchor, festival_anchor_heading);
        }
        sync_showcase_pgeo_model(sc_target);
        std::printf("[FH2] showcase: started '%s' (vfs_recordings=%zu real_rec=%d pgeo=%d)\n",
                    showcase_dir.hud_banner().c_str(), sc_recs, showcase_dir.using_real_recording() ? 1 : 0,
                    gpu_host.has_showcase_pgeo_model() ? 1 : 0);
      }
      const auto hs = fh2_session->hud_summary();
      std::printf("[%s] career: hub=%s hubs=%d/%d boards=%d/%d barns=%d/%d cr=%lld xp=%d\n", badge.c_str(),
                  hs.active_hub_name.c_str(), hs.hubs_visited, hs.total_hubs, hs.bonus_boards_smashed,
                  hs.bonus_boards_total, hs.barns_collected, hs.barns_total, static_cast<long long>(hs.credits),
                  hs.driver_xp);
    } else {
      fh2_session.reset();
    }

    // Load up to 5 distinct real .carbin traffic/road cars + 5 distinct real .carbin Drivatar sports/supercars.
    if (!swappable_cars.empty()) {
      const std::string player_lo = lower_ascii(car_stats.media_name);
      std::vector<std::string> road_cands;
      std::vector<std::string> sport_cands;
      std::vector<std::string> general_cands;
      for (const auto& cname : swappable_cars) {
        const std::string lo = lower_ascii(cname);
        if (lo.empty() || lo == "null" || lo == player_lo) continue;
        const auto* cc = catalog->find_car_by_media(cname);
        if (cc && (cc->class_id >= 4 || cc->performance_index >= 650)) {
          sport_cands.push_back(cname);
        } else if (cc && cc->class_id > 0 && cc->class_id <= 3) {
          road_cands.push_back(cname);
        } else {
          general_cands.push_back(cname);
        }
      }

      auto fill_pool = [&](std::vector<size_t>& dst, std::vector<std::string>& dst_media,
                           const std::vector<size_t>& avoid,
                           const std::vector<std::string>& primary, const std::vector<std::string>& secondary,
                           size_t target_count) {
        auto try_from = [&](const std::vector<std::string>& src) {
          if (src.empty() || dst.size() >= target_count) return;
          const size_t stride = std::max<size_t>(1, src.size() / std::max<size_t>(1, target_count * 3u));
          size_t attempts = 0;
          for (size_t k = 0; k < src.size() && dst.size() < target_count && attempts < 20u; k += stride) {
            ++attempts;
            LoadedCarStats tstats{};
            size_t tidx = player_asset_idx;
            std::string terr;
            if (!gpu_host.load_and_upload_car(vfs, *catalog, src[k], default_car, mat_profile, tstats, tidx, terr)) {
              continue;
            }
            if (tidx == player_asset_idx) continue;
            if (std::find(dst.begin(), dst.end(), tidx) != dst.end()) continue;
            if (std::find(avoid.begin(), avoid.end(), tidx) != avoid.end()) continue;
            dst.push_back(tidx);
            dst_media.push_back(tstats.media_name.empty() ? src[k] : tstats.media_name);
          }
        };
        try_from(primary);
        try_from(secondary);
        try_from(swappable_cars);
      };

      fill_pool(traffic_asset_indices, traffic_asset_media, {}, road_cands, general_cands, 5u);
      fill_pool(drivatar_asset_indices, drivatar_asset_media, traffic_asset_indices, sport_cands, general_cands, 5u);
      // Clean fallback if disc has a tiny car catalog so every slot still uses a real disc .carbin mesh.
      if (traffic_asset_indices.empty()) {
        traffic_asset_indices = drivatar_asset_indices;
        traffic_asset_media = drivatar_asset_media;
      }
      if (drivatar_asset_indices.empty()) {
        drivatar_asset_indices = traffic_asset_indices;
        drivatar_asset_media = traffic_asset_media;
      }
      if (traffic_asset_indices.empty()) {
        traffic_asset_indices.push_back(player_asset_idx);
        traffic_asset_media.push_back(car_stats.media_name);
      }
      if (drivatar_asset_indices.empty()) {
        drivatar_asset_indices.push_back(player_asset_idx);
        drivatar_asset_media.push_back(car_stats.media_name);
      }
      std::printf("[%s] traffic-cars: loaded=%zu traffic + %zu drivatar distinct models\n", badge.c_str(),
                  traffic_asset_indices.size(), drivatar_asset_indices.size());
    }

    // Populate 14 Anthem.nav AI traffic vehicles + 6 roaming Horizon Drivatars, roadside Speed Trap gantries,
    // live regional PostProcessingZones grading, and Mediterranean ocean plane!
    if (!vehicles.empty()) {
      const drive::Vec3 p0 = vehicles[0]->position();
      const drive::Vec3 fwd0 = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
      const double h0 = std::atan2(fwd0.x, fwd0.z);
      const traffic::Roads* roads_ptr =
          (fh2_session && fh2_session->navigation().ready()) ? &fh2_session->navigation().roads() : nullptr;
      fh2_road_ai.populate_initial(roads_ptr, backend->collision(), p0, h0);
      populate_fh2_speed_traps();
      sync_fh2_ocean_and_post_zone(/*log_startup=*/true);
      std::printf("[FH2] road-ai: traffic=%zu drivatars=%zu speed_traps=%zu\n", fh2_road_ai.traffic().size(),
                  fh2_road_ai.drivatars().size(), fh2_speed_traps.size());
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
  } else if (is_fm4) {
    fm4_career = std::make_unique<shift::games::fm4::Fm4CareerSession>();
    fm4_save_path = shift::games::fm4::Fm4CareerSession::default_save_path(base_state_root);
    if (!cfg.no_save && fs::exists(fm4_save_path)) {
      (void)fm4_career->load(fm4_save_path, nullptr);
    }
    if (!fm4_career->loyalty_imported()) {
      const fs::path fm3_saves_dir = base_state_root / "games" / "fm3" / "saves";
      if (fs::exists(fm3_saves_dir)) {
        shift::games::fm4::Fm4LoyaltyImportResult lres{};
        if (fm4_career->import_fm3_loyalty(fm3_saves_dir, lres, nullptr) && !lres.already_imported) {
          std::printf("[FM4] loyalty-import: FM3 Lv %d -> +%lld CR, %zu gift cars\n", lres.fm3_driver_level,
                      static_cast<long long>(lres.bonus_cr_awarded), lres.gift_cars_awarded.size());
        }
      }
    }
    fm4_career->set_active_car_media(car_stats.media_name);
    const std::string active_mk = shift::games::fm4::Fm4CareerSession::infer_make_from_car_media(car_stats.media_name);
    std::printf("[FM4] career: World Tour S%d/%d (%s) - CR %lld - LVL %d - Affinity(%s)=Lv%d (%d%% off) - %s\n",
                fm4_career->world_tour_season(), shift::games::fm4::Fm4CareerSession::kMaxSeason,
                shift::games::fm4::Fm4CareerSession::season_name(fm4_career->world_tour_season()),
                static_cast<long long>(fm4_career->credits()), fm4_career->driver_level(), active_mk.c_str(),
                fm4_career->manufacturer_affinity(active_mk) ? fm4_career->manufacturer_affinity(active_mk)->level : 0,
                fm4_career->upgrade_discount_percent(active_mk), fm4_career->rivals_summary_text().c_str());
  }

  auto build_career_status = [&]() -> std::string {
    if (fh2_session) {
      const auto hs = fh2_session->hud_summary();
      char buf[192];
      std::string display_hub = !current_hub_name.empty() ? current_hub_name : hs.active_hub_name;
      for (char& ch : display_hub) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
      std::snprintf(buf, sizeof(buf), "FH2 %s - CR %lld - LVL %d - BOARDS %d/%d - BARNS %d/%d",
                    hs.road_trip_active ? (std::string("ROAD TRIP: ") + display_hub).c_str()
                                        : (hs.bucket_list_active ? hs.active_bucket_list_name.c_str() : display_hub.c_str()),
                    static_cast<long long>(hs.credits), hs.driver_level, hs.bonus_boards_smashed, hs.bonus_boards_total,
                    hs.barns_collected, hs.barns_total);
      return buf;
    }
    if (fm3_session) {
      return fm3_session->hud_summary();
    }
    if (fm4_career) {
      const std::string mk = shift::games::fm4::Fm4CareerSession::infer_make_from_car_media(car_stats.media_name);
      const auto* aff = fm4_career->manufacturer_affinity(mk);
      const int aff_lv = aff ? aff->level : 0;
      const int disc = fm4_career->upgrade_discount_percent(mk);
      char buf[224];
      std::snprintf(buf, sizeof(buf), "FM4 WORLD TOUR S%d/%d (%s) - CR %lld - LVL %d - AFFINITY %s LV%d (%d%% OFF)",
                    fm4_career->world_tour_season(), shift::games::fm4::Fm4CareerSession::kMaxSeason,
                    shift::games::fm4::Fm4CareerSession::season_name(fm4_career->world_tour_season()),
                    static_cast<long long>(fm4_career->credits()), fm4_career->driver_level(), mk.c_str(), aff_lv, disc);
      return buf;
    }
    return {};
  };

  auto active_fh2_hub_name = [&]() -> std::string {
    if (!current_hub_name.empty()) return current_hub_name;
    if (fh2_session) {
      const auto hs = fh2_session->hud_summary();
      if (!hs.active_hub_name.empty()) return hs.active_hub_name;
    }
    return std::string("Nice");
  };

  auto ensure_fh2_race_ai_grid = [&](size_t desired_total_cars) {
    if (!is_fh2 || showroom_mode || vehicles.empty()) return;
    const size_t target_cars = std::clamp<size_t>(desired_total_cars, vehicles.size(), 8u);
    if (vehicles.size() >= target_cars) {
      total_cars = vehicles.size();
      if (field_fx.size() < total_cars) field_fx.resize(total_cars);
      return;
    }

    // Build an already-loaded rival asset pool (drivatars first, then road traffic) for zero load hitch.
    std::vector<std::pair<size_t, std::string>> loaded_pool;
    auto add_pool_entry = [&](size_t aidx, std::string_view media) {
      for (const auto& existing : loaded_pool) {
        if (existing.first == aidx) return;
      }
      loaded_pool.emplace_back(aidx, media.empty() ? car_stats.media_name : std::string(media));
    };
    for (size_t di = 0; di < drivatar_asset_indices.size(); ++di) {
      const std::string_view m = (di < drivatar_asset_media.size()) ? std::string_view(drivatar_asset_media[di])
                                                                    : std::string_view(car_stats.media_name);
      add_pool_entry(drivatar_asset_indices[di], m);
    }
    for (size_t ti = 0; ti < traffic_asset_indices.size(); ++ti) {
      const std::string_view m = (ti < traffic_asset_media.size()) ? std::string_view(traffic_asset_media[ti])
                                                                   : std::string_view(car_stats.media_name);
      add_pool_entry(traffic_asset_indices[ti], m);
    }
    if (loaded_pool.empty()) {
      loaded_pool.emplace_back(player_asset_idx, car_stats.media_name);
    }

    const drive::Vec3 p0 = vehicles[0]->position();
    const drive::Vec3 f0 = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
    const double h0 = std::atan2(f0.x, f0.z);

    while (vehicles.size() < target_cars) {
      const size_t i = vehicles.size();
      const auto& entry = loaded_pool[(i - 1u) % loaded_pool.size()];
      car_asset_indices.push_back(entry.first);
      car_media_names.push_back(entry.second);
      car_paints.push_back(
          resolve_oem_paint_for_car(catalog.get(), entry.second, kGridPaints[i % kGridPaints.size()]));
      grid_class_tiers.push_back(0);

      WaveDVehicleBuildDetails rdet{};
      drive::CarParams rival_params = build_vehicle_params_from_catalog_detailed(
          catalog.get(), vfs, entry.second, nullptr, nullptr, handling_policy.substep_hz, badge, &rdet);
      car_half_extents.push_back(rdet.half_extents);
      car_offroad_front_grip.push_back(rdet.offroad_front_grip);
      car_offroad_rear_grip.push_back(rdet.offroad_rear_grip);
      car_offroad_power.push_back(rdet.offroad_power);
      car_sim_damage.push_back(drive::Vehicle::DamageMods{});

      auto veh = std::make_unique<drive::Vehicle>(rival_params);
      const double sx = p0.x + ((i % 2u == 0u) ? -2.0 : 2.0);
      const double sz = p0.z + double(i) * 6.5;
      double gy = p0.y;
      (void)backend->collision().sample_height(sx, sz, gy);
      veh->reset(drive::Vec3{sx, gy + 0.18, sz}, h0);
      veh->settle_on_ground(*ground);
      vehicles.push_back(std::move(veh));

      drive::ConsumablesState cs{};
      drive::init_consumables(cs, rival_params, tuning, 55.0);
      consumables.push_back(cs);
      pit_ctrls.push_back(drive::PitStopController{});
      field_fx.push_back(VehicleVisualEffectsState{});

      if (racing_line) {
        race::AiDriverProfile prof{};
        prof.skill = std::clamp(0.84 + double(i % 4) * 0.04, 0.78, 0.98);
        prof.preferred_lane = (i % 2 == 0) ? -0.22 : 0.22;
        auto brain = std::make_unique<race::UnifiedSplineAiBrain>(*racing_line, prof);
        brain->configure_for_vehicle(vehicles.back()->params());
        brains.push_back(std::move(brain));
      }
    }

    total_cars = vehicles.size();
    if (racing_line) {
      race::RaceRulesConfig rcfg{};
      rcfg.mode =
          racing_line->is_closed_circuit() ? race::RaceModeKind::kCircuitRace : race::RaceModeKind::kPointToPoint;
      rcfg.total_laps = racing_line->is_closed_circuit() ? 3u : 1u;
      director.configure(*racing_line, rcfg, total_cars);
      configure_race_director_checkpoints(director, *racing_line, /*is_cross_country=*/false);
    }
    std::printf("[FH2] dynamic-ai-grid: spawned championship field -> total_cars=%zu (pool=%zu loaded models)\n",
                total_cars, loaded_pool.size());
  };

  auto build_fh2_eligibility_for_car = [&](const shift::catalog::CatalogCar* cc) {
    shift::games::fh2::Fh2CarEligibilityInput elig{};
    if (cc) {
      elig.pi = (cc->performance_index > 0) ? cc->performance_index : 750;
      elig.class_id = (cc->class_id > 0) ? cc->class_id : 4;
      elig.props.year = (cc->year > 0) ? uint32_t(cc->year) : 0u;
      elig.props.value = (cc->base_cost > 0) ? uint32_t(cc->base_cost) : 0u;
      elig.props.make = (cc->make_id > 0) ? uint16_t(cc->make_id) : 0u;
      elig.props.drive_type = (cc->drive_type_id > 0) ? uint8_t(cc->drive_type_id) : 0u;
    } else {
      elig.pi = 750;
      elig.class_id = 4;
    }
    return elig;
  };

  auto setup_fh2_championship_route = [&]() -> bool {
    if (!is_fh2 || showroom_mode || vehicles.empty()) return false;
    const drive::Vec3 p0 = vehicles[0]->position();
    const drive::Vec3 f0 = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
    const double h0 = std::atan2(f0.x, f0.z);

    race::AiLineFile chosen_line{};
    std::string route_source;

    auto validate_and_ground_line = [&](race::AiLineFile& line, double max_start_dist_m) -> bool {
      if (line.points.size() < 16u) return false;
      if (race::centre_length(line) < 260.0) return false;
      const auto& pt0 = line.points.front();
      if (std::hypot(double(pt0.x) - p0.x, double(pt0.z) - p0.z) > max_start_dist_m) return false;
      double hy0 = double(pt0.y);
      if (!backend->collision().sample_height(double(pt0.x), double(pt0.z), hy0)) return false;
      int grounded_samples = 0;
      const size_t check_count = std::min<size_t>(line.points.size(), 16u);
      for (size_t i = 0; i < check_count; ++i) {
        double hy = double(line.points[i].y);
        if (backend->collision().sample_height(double(line.points[i].x), double(line.points[i].z), hy)) {
          ++grounded_samples;
        }
      }
      if (grounded_samples < int(check_count * 3u / 4u)) return false;
      for (auto& pt : line.points) {
        double hy = double(pt.y);
        if (backend->collision().sample_height(double(pt.x), double(pt.z), hy) && std::isfinite(hy)) {
          pt.y = float(hy);
        }
      }
      return true;
    };

    // 1. Prefer real .owt route already loaded by Fh2ChampionshipSession if grounded near active hub.
    if (fh2_session && fh2_session->championship().has_owt_route()) {
      race::AiLineFile cand = fh2_session->championship().active_owt();
      if (validate_and_ground_line(cand, 480.0)) {
        chosen_line = std::move(cand);
        route_source = "championship_owt";
      }
    }

    // 2. Probe Media/aiopenworld.zip for the closest grounded .owt route to the active hub.
    if (chosen_line.points.empty()) {
      shift::vfs::StreamingZipArchive owt_zip;
      if (owt_zip.open(vfs, "media/aiopenworld.zip", nullptr)) {
        const auto members = owt_zip.list_members_with_suffix(".owt");
        double best_dist = 1e30;
        std::string best_member;
        race::AiLineFile best_cand;
        const size_t scan_limit = std::min<size_t>(members.size(), 64u);
        const size_t stride = std::max<size_t>(1u, members.size() / std::max<size_t>(1u, scan_limit));
        std::vector<uint8_t> bytes;
        for (size_t mi = 0; mi < members.size(); mi += stride) {
          bytes.clear();
          if (!owt_zip.read_member(members[mi], bytes, nullptr)) continue;
          race::AiLineFile parsed{};
          if (!race::parse_owt(bytes, parsed, nullptr) || parsed.points.size() < 16u) continue;
          if (race::centre_length(parsed) < 260.0) continue;
          const auto& spt = parsed.points.front();
          const double d = std::hypot(double(spt.x) - p0.x, double(spt.z) - p0.z);
          if (d < best_dist && validate_and_ground_line(parsed, 480.0)) {
            best_dist = d;
            best_member = members[mi];
            best_cand = std::move(parsed);
          }
        }
        if (!best_cand.points.empty()) {
          chosen_line = std::move(best_cand);
          route_source = best_member;
        }
      }
    }

    // 3. Smooth grounded forward Anthem.nav race spline fallback so all 8 cars race cleanly on loaded terrain.
    if (chosen_line.points.empty()) {
      const traffic::Roads* roads_ptr =
          (fh2_session && fh2_session->navigation().ready() && !fh2_session->navigation().roads().roads().empty())
              ? &fh2_session->navigation().roads()
              : nullptr;
      std::vector<Fh2GpsPathSample> nav_samples;
      double unused_phase = 0.0;
      bool unused_roads = false;
      sample_fh2_nav_forward_chain(roads_ptr, p0, std::sin(h0), std::cos(h0), false, 0.0, 0.0, 1400.0, 10.0,
                                   nav_samples, unused_phase, unused_roads);
      chosen_line.version = 1;
      chosen_line.closed = false;
      chosen_line.points.reserve(nav_samples.size());
      for (const auto& s : nav_samples) {
        double hy = s.y;
        (void)backend->collision().sample_height(s.x, s.z, hy);
        const double tl = std::max(1e-5, std::hypot(s.tx, s.tz));
        const double tx = s.tx / tl;
        const double tz = s.tz / tl;
        constexpr float kHalfW = 6.5f;
        race::AiLinePoint pt{};
        pt.x = float(s.x);
        pt.y = float(hy);
        pt.z = float(s.z);
        pt.lx = float(-tz * double(kHalfW));
        pt.ly = 0.0f;
        pt.lz = float(tx * double(kHalfW));
        pt.offset = 0.0f;
        chosen_line.points.push_back(pt);
      }
      route_source = unused_roads ? "anthem_nav_spline" : "forward_spline";
    }

    if (chosen_line.points.size() < 4u) return false;
    owt_provider = std::make_unique<race::OwtRacingLineProvider>(std::move(chosen_line));
    racing_line = owt_provider.get();

    race::RaceRulesConfig rcfg{};
    rcfg.mode = racing_line->is_closed_circuit() ? race::RaceModeKind::kCircuitRace : race::RaceModeKind::kPointToPoint;
    rcfg.total_laps = racing_line->is_closed_circuit() ? 3u : 1u;
    director.configure(*racing_line, rcfg, total_cars);
    bool is_cc_route = false;
    if (fh2_session && fh2_session->championship().is_active()) {
      const auto& ch = fh2_session->championship();
      const std::string rname =
          lower_ascii(ch.definition().name + " " + (ch.current_stage() ? ch.current_stage()->name : std::string()));
      is_cc_route = (rname.find("cross") != std::string::npos || rname.find("country") != std::string::npos ||
                     rname.find("offroad") != std::string::npos || rname.find("rally") != std::string::npos);
    }
    configure_race_director_checkpoints(director, *racing_line, is_cc_route);
    grid = director.build_starting_grid(total_cars, /*row_spacing_m=*/7.5, /*lateral_offset_m=*/2.0);
    if (total_cars > 2u) {
      std::reverse(grid.begin(), grid.end());
      std::swap(grid[0], grid[total_cars / 2u]);
    } else if (total_cars == 2u) {
      std::reverse(grid.begin(), grid.end());
    }
    brains.clear();
    for (size_t i = 0; i < total_cars && i < grid.size(); ++i) {
      double gy = grid[i].y;
      double hit_y = 0.0;
      if (backend->collision().sample_height(grid[i].x, grid[i].z, hit_y)) gy = hit_y;
      vehicles[i]->reset(drive::Vec3{grid[i].x, gy + 0.18, grid[i].z}, grid[i].heading_rad);
      vehicles[i]->settle_on_ground(*ground);
      drive::init_consumables(consumables[i], vehicles[i]->params(), tuning, 55.0);
      pit_ctrls[i] = drive::PitStopController{};
      race::AiDriverProfile prof{};
      prof.skill = (i == 0) ? 0.96 : std::clamp(0.84 + double(i % 4) * 0.04, 0.78, 0.98);
      prof.preferred_lane = (i % 2 == 0) ? -0.22 : 0.22;
      auto brain = std::make_unique<race::UnifiedSplineAiBrain>(*racing_line, prof);
      brain->configure_for_vehicle(vehicles[i]->params());
      brains.push_back(std::move(brain));
    }
    std::printf("[FH2] championship-route: source=%s pts=%zu len=%.1fm closed=%d cars=%zu\n", route_source.c_str(),
                racing_line->ai_line().points.size(), racing_line->lap_length_m(),
                racing_line->is_closed_circuit() ? 1 : 0, total_cars);
    return true;
  };

  auto start_fh2_championship_live = [&](int64_t champ_id) -> bool {
    if (!fh2_session) return false;
    const auto* def = fh2_session->catalog().find_championship(champ_id);
    if (!def && !fh2_session->catalog().championships.empty()) {
      def = &fh2_session->catalog().championships.front();
    }
    if (!def) return false;

    const auto* active_cc = catalog ? catalog->find_car_by_media(car_stats.media_name) : nullptr;
    const shift::games::fh2::Fh2CarEligibilityInput elig = build_fh2_eligibility_for_car(active_cc);
    const auto* bucket = fh2_session->catalog().find_bucket(def->car_bucket_id);

    std::string elig_reason;
    bool bucket_fallback_used = false;
    bool started = false;
    if (!bucket || shift::games::fh2::check_car_bucket_eligibility(*bucket, elig, &elig_reason)) {
      std::string cerr;
      started = fh2_session->start_championship(def->id, elig, &cerr);
      if (!started && !cerr.empty()) {
        board_toast_timer = 4.2f;
        board_toast_title = "CHAMPIONSHIP UNAVAILABLE";
        board_toast_detail = upper_ascii(cerr);
        return false;
      }
    } else {
      // Check whether the player owns any eligible car in this CarBucket before allowing a fallback.
      std::string owned_elig_label;
      if (catalog) {
        for (const auto& gc : fh2_session->garage().cars) {
          for (const auto& cc : catalog->cars()) {
            if (int64_t(cc.id) != gc.car_id) continue;
            if (lower_ascii(cc.media_name) == lower_ascii(car_stats.media_name)) break;
            const auto cand_elig = build_fh2_eligibility_for_car(&cc);
            if (shift::games::fh2::check_car_bucket_eligibility(*bucket, cand_elig, nullptr)) {
              owned_elig_label = resolve_car_label(cc.media_name);
              if (owned_elig_label.empty()) owned_elig_label = cc.media_name;
              break;
            }
            break;
          }
          if (!owned_elig_label.empty()) break;
        }
      }
      if (!owned_elig_label.empty()) {
        board_toast_timer = 4.8f;
        board_toast_title = "INELIGIBLE CAR FOR " + upper_ascii(bucket->name);
        board_toast_detail = "SWITCH TO " + upper_ascii(owned_elig_label) + " IN GARAGE TO ENTER";
        std::printf("[FH2] championship blocked by CarBuckets (%s): %s (owned eligible: %s)\n",
                    bucket->name.c_str(), elig_reason.c_str(), owned_elig_label.c_str());
        return false;
      }
      // Player owns no eligible car in this division: allow open-class fallback with an explicit HUD toast.
      std::string cerr;
      started = fh2_session->championship().start(*def, nullptr, elig, &vfs, &cerr);
      bucket_fallback_used = started;
    }
    if (!started) return false;

    fh2_intro_active = false;
    fh2_h2h.cancel();
    fh2_showdown.active = false;
    fh2_car_meet_active = false;
    fh2_car_meet_cars.clear();
    fh2_fnf_active = false;
    fh2_fnf_has_finish = false;
    fh2_champ_stage_awarded = false;
    fh2_champ_next_stage_ready = false;
    fh2_champ_last_completed_stage = 0;
    if (showcase_dir.active()) {
      showcase_dir.reset();
      gpu_host.clear_showcase_pgeo_model();
    }
    if (smash_world_loaded) {
      smash_world.set_active_route(0);
    }
    ensure_fh2_race_ai_grid(8u);
    (void)setup_fh2_championship_route();
    if (bucket_fallback_used && bucket) {
      board_toast_timer = 4.6f;
      board_toast_title = "OPEN DIVISION FALLBACK  //  " + upper_ascii(bucket->name);
      board_toast_detail = "NO ELIGIBLE CAR OWNED (" + upper_ascii(elig_reason) + ") - ENTERING OPEN CLASS";
    }
    std::printf("[FH2] championship started: '%s' (stages=%zu, cars=%zu, fallback=%d)\n", def->name.c_str(),
                def->stages.size(), total_cars, bucket_fallback_used ? 1 : 0);
    return true;
  };

  auto launch_fh2_next_championship_stage = [&]() -> bool {
    if (!is_fh2 || !fh2_session || !fh2_session->championship().is_active() ||
        fh2_session->championship().is_championship_complete()) {
      fh2_champ_next_stage_ready = false;
      return false;
    }
    fh2_champ_next_stage_ready = false;
    fh2_champ_stage_awarded = false;
    ensure_fh2_race_ai_grid(8u);
    if (!setup_fh2_championship_route()) return false;
    skid_sys.clear();
    prev_player_lap = 1u;
    prev_player_lap_s = 0.0;
    player_last_lap_s = 0.0;
    const auto& ch = fh2_session->championship();
    const int stg_num = std::min(int(ch.current_stage_index()) + 1, std::max(1, int(ch.total_stages())));
    const int stg_tot = std::max(1, int(ch.total_stages()));
    board_toast_timer = 3.8f;
    board_toast_title = "CHAMPIONSHIP STAGE " + std::to_string(stg_num) + "/" + std::to_string(stg_tot) + " STARTED";
    board_toast_detail = upper_ascii(ch.current_stage() ? ch.current_stage()->name : ch.definition().name);
    std::printf("[FH2] championship next stage launched: %d/%d '%s' (cars=%zu)\n", stg_num, stg_tot,
                ch.current_stage() ? ch.current_stage()->name.c_str() : ch.definition().name.c_str(), total_cars);
    return true;
  };

  auto start_fh2_road_trip_live = [&](int hub_idx) -> bool {
    if (!fh2_session || vehicles.empty()) return false;
    const auto& hubs = fh2_session->catalog().hubs;
    if (hubs.empty()) return false;
    const int clamped_idx = std::clamp(hub_idx, 0, int(hubs.size()) - 1);
    (void)fh2_session->start_road_trip(clamped_idx);
    const auto& hub = hubs[size_t(clamped_idx)];
    fh2_map_waypoint_active = true;
    fh2_map_waypoint_pos = hub.position;
    const drive::Vec3 p0 = vehicles[0]->position();
    if (fh2_session->navigation().ready()) {
      (void)fh2_session->navigation().set_gps_destination(hub.position[0], hub.position[2],
                                                          traffic::GpsDestKind::kFestival, hub.display_name, p0.x,
                                                          p0.z);
    }
    std::string up_hub = hub.display_name;
    for (char& ch : up_hub) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    board_toast_timer = 4.0f;
    board_toast_title = "HORIZON ROAD TRIP  ->  " + up_hub;
    board_toast_detail = "FOLLOW CYAN GPS RIBBON TO " + up_hub + " FESTIVAL HUB";
    std::printf("[FH2] roadtrip started -> hub=%s (idx=%d)\n", hub.display_name.c_str(), clamped_idx);
    return true;
  };

  auto start_fh2_bucket_list_live_core = [&](int bl_id) -> bool {
    if (!fh2_session || vehicles.empty()) return false;
    if (!fh2_session->start_bucket_list(bl_id)) {
      if (!fh2_session->start_bucket_list(1)) return false;
    }
    fh2_intro_active = false;
    fh2_h2h.cancel();
    fh2_car_meet_active = false;
    fh2_car_meet_cars.clear();
    fh2_fnf_active = false;
    if (showcase_dir.active()) {
      showcase_dir.reset();
      gpu_host.clear_showcase_pgeo_model();
    }
    fh2_bl_was_active = fh2_session->bucket_list().is_active();
    fh2_bl_active_id = fh2_session->bucket_list().active_id();
    fh2_bl_peak_kmh = 0.0;
    if (const auto* def = fh2_session->bucket_list().active_def()) {
      if (def->objective == shift::games::fh2::Fh2BucketListObjective::kTimeToDestination) {
        fh2_map_waypoint_active = true;
        fh2_map_waypoint_pos = def->end_pos;
        const drive::Vec3 p0 = vehicles[0]->position();
        if (fh2_session->navigation().ready()) {
          (void)fh2_session->navigation().set_gps_destination(def->end_pos[0], def->end_pos[2],
                                                              traffic::GpsDestKind::kFestivalRace, def->name, p0.x, p0.z);
        }
      }
      std::printf("[FH2] bucket-list started: #%d '%s' (hero=%s, limit=%.0fs)\n", def->id, def->name.c_str(),
                  def->hero_car_media.c_str(), def->time_limit_s);
    }
    return true;
  };

  auto start_fh2_h2h_live = [&](uint8_t h2h_ai_diff = 3u) -> bool {
    if (!is_fh2 || showroom_mode || !fh2_session || vehicles.empty()) return false;
    const drive::Vec3 p0 = vehicles[0]->position();
    const drive::Vec3 f0 = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
    const double h0 = std::atan2(f0.x, f0.z);

    uint32_t chosen_id = 0;
    std::string chosen_name = "L. ROSSI";
    size_t chosen_slot = 0;
    std::array<float, 3> chosen_paint{0.92f, 0.14f, 0.62f};
    double chosen_dist = 1e30;
    for (const auto& dr : fh2_road_ai.drivatars()) {
      if (!dr.active) continue;
      const double d = std::hypot(dr.position.x - p0.x, dr.position.z - p0.z);
      if (d < chosen_dist) {
        chosen_dist = d;
        chosen_id = dr.id;
        chosen_name = dr.name;
        chosen_slot = dr.asset_slot;
        chosen_paint = dr.paint;
      }
    }
    (void)fh2_session->start_head_to_head(chosen_id);

    const traffic::Roads* roads_ptr =
        (fh2_session->navigation().ready() && !fh2_session->navigation().roads().roads().empty())
            ? &fh2_session->navigation().roads()
            : nullptr;
    std::vector<Fh2GpsPathSample> h2h_path;
    double unused_phase = 0.0;
    bool unused_used = false;
    sample_fh2_nav_forward_chain(roads_ptr, p0, std::sin(h0), std::cos(h0), false, 0.0, 0.0, 650.0, 10.0, h2h_path,
                                 unused_phase, unused_used);
    drive::Vec3 fin_pos{p0.x + std::sin(h0) * 650.0, p0.y, p0.z + std::cos(h0) * 650.0};
    std::vector<std::array<float, 3>> route_pts;
    route_pts.reserve(h2h_path.size());
    for (const auto& smp : h2h_path) {
      double hy = smp.y;
      (void)backend->collision().sample_height(smp.x, smp.z, hy);
      route_pts.push_back({float(smp.x), float(hy), float(smp.z)});
    }
    if (!route_pts.empty()) {
      fin_pos = {double(route_pts.back()[0]), double(route_pts.back()[1]), double(route_pts.back()[2])};
    }

    std::string rival_media = car_stats.media_name;
    fh2_h2h_rival_asset_idx = player_asset_idx;
    if (!drivatar_asset_indices.empty()) {
      const size_t slot = chosen_slot % drivatar_asset_indices.size();
      fh2_h2h_rival_asset_idx = drivatar_asset_indices[slot];
      if (slot < drivatar_asset_media.size()) rival_media = drivatar_asset_media[slot];
    } else if (!traffic_asset_indices.empty()) {
      const size_t slot = chosen_slot % traffic_asset_indices.size();
      fh2_h2h_rival_asset_idx = traffic_asset_indices[slot];
      if (slot < traffic_asset_media.size()) rival_media = traffic_asset_media[slot];
    }
    fh2_h2h_rival_paint = resolve_oem_paint_for_car(catalog.get(), rival_media, chosen_paint);
    WaveDVehicleBuildDetails hdet{};
    const drive::CarParams rival_params = build_vehicle_params_from_catalog_detailed(
        catalog.get(), vfs, rival_media, nullptr, nullptr, handling_policy.substep_hz, badge, &hdet);
    fh2_h2h_rival_extents = hdet.half_extents;
    fh2_h2h_rival_sim_damage = drive::Vehicle::DamageMods{};
    drive::Vec3 rival_start{p0.x + std::sin(h0) * 11.0 + std::cos(h0) * 3.2, p0.y,
                            p0.z + std::cos(h0) * 11.0 - std::sin(h0) * 3.2};
    if (double rgy = rival_start.y; backend->collision().sample_height(rival_start.x, rival_start.z, rgy))
      rival_start.y = rgy + 0.18;
    fh2_h2h.start(rival_params, rival_start, h0, fin_pos, route_pts, chosen_name, 5000, h2h_ai_diff);
    fh2_map_waypoint_active = true, fh2_map_waypoint_pos = {fin_pos.x, fin_pos.y, fin_pos.z};
    if (fh2_session->navigation().ready())
      (void)fh2_session->navigation().set_gps_destination(fin_pos.x, fin_pos.z, traffic::GpsDestKind::kFestivalRace,
                                                          "H2H Finish", p0.x, p0.z);
    board_toast_timer = 3.5f, board_toast_title = "HEAD-TO-HEAD VS " + chosen_name;
    board_toast_detail = "FIRST TO THE MAGENTA FINISH ARCH WINS +5,000 CR & +1,500 XP";
    std::printf("[FH2] head-to-head started vs %s (%s, dist=%.0fm)\n", chosen_name.c_str(), rival_media.c_str(),
                fh2_h2h.total_distance_m());
    return true;
  };

  auto enter_fh2_car_meet_live = [&](std::string_view hub_key) -> bool {
    if (!is_fh2 || showroom_mode || !fh2_session || vehicles.empty()) return false;
    std::string key_lo = lower_ascii(hub_key);
    if (key_lo.empty()) key_lo = "nice";
    if (!fh2_session->enter_car_meet(key_lo)) {
      (void)fh2_session->enter_car_meet("nice");
    }
    fh2_intro_active = false;
    fh2_h2h.cancel();
    if (showcase_dir.active()) {
      showcase_dir.reset();
      gpu_host.clear_showcase_pgeo_model();
    }
    fh2_car_meet_active = true;
    fh2_car_meet_cars.clear();

    const drive::Vec3 p0 = vehicles[0]->position();
    const drive::Vec3 f0 = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
    const double h0 = std::atan2(f0.x, f0.z);
    const double fx = std::sin(h0);
    const double fz = std::cos(h0);
    const double rx = fz;
    const double rz = -fx;

    // Park 5 distinct OEM-painted showcase cars in a neat roadside fan arc ahead of the player (+ player = 6 cars),
    // kept well inside the promenade carriageway clear of the right-hand HORIZON concrete barrier.
    const double arc_cx = p0.x + fx * 17.0 - rx * 1.2;
    const double arc_cz = p0.z + fz * 17.0 - rz * 1.2;
    constexpr double kArcRadius = 6.2;
    static constexpr std::array<double, 5> kFanAngles = {-0.74, -0.37, 0.0, 0.37, 0.74};
    static constexpr std::array<std::array<float, 3>, 5> kMeetFallbackPaints{{
        {0.86f, 0.12f, 0.10f},
        {0.10f, 0.44f, 0.88f},
        {0.96f, 0.72f, 0.08f},
        {0.92f, 0.93f, 0.96f},
        {0.94f, 0.40f, 0.08f},
    }};
    for (size_t ci = 0; ci < 5u; ++ci) {
      const double a = h0 + kFanAngles[ci];
      const double px = arc_cx + std::sin(a) * kArcRadius;
      const double pz = arc_cz + std::cos(a) * kArcRadius;
      const double face_h = std::atan2(p0.x - px, p0.z - pz);
      double py = p0.y;
      drive::Quat pori{};
      ground_road_vehicle_4wheels(backend->collision(), px, pz, py, face_h, py, pori);

      size_t asset_idx = player_asset_idx;
      std::string_view media;
      if (ci < drivatar_asset_indices.size()) {
        asset_idx = drivatar_asset_indices[ci];
        if (ci < drivatar_asset_media.size()) media = drivatar_asset_media[ci];
      } else if (!traffic_asset_indices.empty()) {
        const size_t ti = ci % traffic_asset_indices.size();
        asset_idx = traffic_asset_indices[ti];
        if (ti < traffic_asset_media.size()) media = traffic_asset_media[ti];
      } else if (!drivatar_asset_indices.empty()) {
        const size_t di = ci % drivatar_asset_indices.size();
        asset_idx = drivatar_asset_indices[di];
        if (di < drivatar_asset_media.size()) media = drivatar_asset_media[di];
      }
      Fh2CarMeetShowcaseCar sc{};
      sc.position = {px, py, pz};
      sc.orientation = pori;
      sc.asset_index = asset_idx;
      sc.paint = resolve_oem_paint_for_car(catalog.get(), media, kMeetFallbackPaints[ci]);
      fh2_car_meet_cars.push_back(sc);
    }
    std::printf("[FH2] car-meet entered: hub=%s showcase_cars=%zu (+player=6)\n", key_lo.c_str(),
                fh2_car_meet_cars.size());
    return true;
  };

  auto start_fh2_car_meet_showdown_live = [&]() -> bool {
    if (!is_fh2 || showroom_mode || !fh2_session || vehicles.empty()) return false;
    if (!fh2_session->car_meets().in_car_meet()) {
      (void)fh2_session->enter_car_meet(active_fh2_hub_name());
    }
    const auto& builds = fh2_session->car_meets().showcase_builds();
    const size_t opp_idx = builds.empty() ? 0u : (fh2_showdown.opponent_idx % builds.size());
    if (!fh2_session->car_meets().start_showdown(opp_idx, 804.67)) return false;

    const drive::Vec3 p0 = vehicles[0]->position();
    const drive::Vec3 f0 = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
    const double h0 = std::atan2(f0.x, f0.z);
    const traffic::Roads* roads_ptr =
        (fh2_session->navigation().ready() && !fh2_session->navigation().roads().roads().empty())
            ? &fh2_session->navigation().roads()
            : nullptr;
    std::vector<Fh2GpsPathSample> sd_path;
    double unused_phase = 0.0;
    bool unused_used = false;
    sample_fh2_nav_forward_chain(roads_ptr, p0, std::sin(h0), std::cos(h0), false, 0.0, 0.0, 804.67, 10.0, sd_path,
                                 unused_phase, unused_used);
    std::array<double, 3> fin_pos{p0.x + std::sin(h0) * 804.67, p0.y, p0.z + std::cos(h0) * 804.67};
    float fin_head = float(h0);
    if (!sd_path.empty()) {
      const auto& last = sd_path.back();
      double hy = last.y;
      (void)backend->collision().sample_height(last.x, last.z, hy);
      fin_pos = {last.x, hy, last.z};
      fin_head = float(std::atan2(last.tx, last.tz));
    }

    fh2_car_meet_active = false;
    fh2_car_meet_cars.clear();
    fh2_h2h.cancel();
    fh2_showdown = Fh2LiveShowdownState{};
    fh2_showdown.active = true;
    fh2_showdown.opponent_idx = opp_idx;
    fh2_showdown.opponent_name = (opp_idx < builds.size() && !builds[opp_idx].driver_name.empty())
                                     ? builds[opp_idx].driver_name
                                     : std::string("CAR MEET RIVAL");
    fh2_showdown.start_pos = {p0.x, p0.y, p0.z};
    fh2_showdown.finish_pos = fin_pos;
    fh2_showdown.finish_heading_rad = fin_head;
    fh2_showdown.distance_m = std::max(200.0, std::hypot(fin_pos[0] - p0.x, fin_pos[2] - p0.z));
    fh2_showdown.elapsed_s = 0.0;

    fh2_map_waypoint_active = true;
    fh2_map_waypoint_pos = fin_pos;
    if (fh2_session->navigation().ready()) {
      (void)fh2_session->navigation().set_gps_destination(fin_pos[0], fin_pos[2], traffic::GpsDestKind::kFestivalRace,
                                                          "Car Meet Showdown Finish", p0.x, p0.z);
    }
    board_toast_timer = 4.0f;
    board_toast_title = "CAR MEET SHOWDOWN VS " + upper_ascii(fh2_showdown.opponent_name);
    board_toast_detail = "HALF-MILE DRAG TO THE FINISH LINE  -  FLOOR IT!";
    std::printf("[FH2] car-meet showdown started vs %s (dist=%.0fm)\n", fh2_showdown.opponent_name.c_str(),
                fh2_showdown.distance_m);
    return true;
  };

  auto setup_fh2_fnf_finish_waypoint = [&]() {
    if (!is_fh2 || !fh2_session || vehicles.empty()) return;
    const drive::Vec3 p0 = vehicles[0]->position();
    const drive::Vec3 f0 = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
    const double h0 = std::atan2(f0.x, f0.z);
    const traffic::Roads* roads_ptr =
        (fh2_session->navigation().ready() && !fh2_session->navigation().roads().roads().empty())
            ? &fh2_session->navigation().roads()
            : nullptr;
    std::vector<Fh2GpsPathSample> fnf_path;
    double unused_phase = 0.0;
    bool unused_used = false;
    sample_fh2_nav_forward_chain(roads_ptr, p0, std::sin(h0), std::cos(h0), false, 0.0, 0.0, 700.0, 10.0, fnf_path,
                                 unused_phase, unused_used);
    fh2_fnf_finish_pos = {p0.x + std::sin(h0) * 700.0, p0.y, p0.z + std::cos(h0) * 700.0};
    if (!fnf_path.empty()) {
      const auto& last = fnf_path.back();
      double hy = last.y;
      (void)backend->collision().sample_height(last.x, last.z, hy);
      fh2_fnf_finish_pos = {last.x, hy, last.z};
    }
    fh2_fnf_has_finish = true;
    fh2_map_waypoint_active = true;
    fh2_map_waypoint_pos = fh2_fnf_finish_pos;
    if (fh2_session->navigation().ready()) {
      (void)fh2_session->navigation().set_gps_destination(fh2_fnf_finish_pos[0], fh2_fnf_finish_pos[2],
                                                          traffic::GpsDestKind::kFestivalRace, "F&F Objective", p0.x,
                                                          p0.z);
    }
  };

  // Boot-time FH2 live playable --mode triggers (intro, championship, bucketlist, roadtrip, carmeet, h2h, fnf).
  if (is_fh2 && !showroom_mode && fh2_session && !vehicles.empty()) {
    if (mode_lo == "intro") {
      fh2_session->start_opening_sequence();
      while (fh2_session->opening().stage() != shift::games::fh2::Fh2OpeningStage::kHuracanArrivalDrive &&
             fh2_session->opening().advance_stage()) {
      }
      fh2_intro_active = true;
      fh2_intro_picker_opened = false;
      fh2_intro_driven_m = 0.0;
      fh2_intro_last_pos = vehicles[0]->position();
      fh2_intro_has_last_pos = true;
      if (!fh2_session->catalog().hubs.empty()) {
        const auto& nice_hub = fh2_session->catalog().hubs.front();
        fh2_map_waypoint_active = true;
        fh2_map_waypoint_pos = nice_hub.position;
        if (fh2_session->navigation().ready()) {
          const drive::Vec3 p0 = vehicles[0]->position();
          (void)fh2_session->navigation().set_gps_destination(nice_hub.position[0], nice_hub.position[2],
                                                              traffic::GpsDestKind::kFestival, "Nice Festival", p0.x,
                                                              p0.z);
        }
      }
      std::printf("[FH2] intro-sequence started: car=%s stage=%s\n", car_stats.media_name.c_str(),
                  shift::games::fh2::to_string(fh2_session->opening().stage()));
    } else if (mode_lo == "championship") {
      (void)start_fh2_championship_live(1);
    } else if (mode_lo == "bucketlist") {
      (void)start_fh2_bucket_list_live_core(1);
    } else if (mode_lo == "roadtrip") {
      (void)start_fh2_road_trip_live(0);
    } else if (mode_lo == "carmeet") {
      (void)enter_fh2_car_meet_live(active_fh2_hub_name());
    } else if (mode_lo == "h2h" || mode_lo == "headtohead") {
      (void)start_fh2_h2h_live();
    } else if (mode_lo == "fnf") {
      fh2_fnf_active = true;
      fh2_fnf_event_idx = 0;
      const auto& fevs = fh2_session->fnf_events();
      for (size_t fi = 0; fi < fevs.size(); ++fi) {
        if (!fevs[fi].completed) {
          fh2_fnf_event_idx = int(fi);
          break;
        }
      }
      setup_fh2_fnf_finish_waypoint();
      std::printf("[FH2] fnf-mode started: event=%d/%zu\n", fh2_fnf_event_idx + 1, fevs.size());
    }
  }

  Ui4AtlasSlot fh2_logo_slot{};
  auto build_ui_view_model = [&](const std::string& career_line, const std::string& radio_line,
                                 double sim_time = 0.0) -> shift::ui::UiViewModel {
    shift::ui::UiViewModel vm{};
    const auto& veh = *vehicles[0];
    const drive::Vec3 vpos = veh.position();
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
    vm.set_number("player_x", float(vpos.x));
    vm.set_number("player_y", float(vpos.y));
    vm.set_number("player_z", float(vpos.z));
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

    const std::string display_track_label = resolve_track_label(track_label, track_label);
    vm.set_string("car_name", resolve_car_label(car_stats.media_name));
    vm.set_string("track_name", display_track_label);
    vm.set_string("radio", radio_line);
    vm.set_string("soundtrack", radio_line);
    vm.set_string("career_status", career_line);
    vm.set_string("screen", multi_game_ui_screen_name(ui4_host.active_screen()));
    vm.set_string("locale_code", upper_ascii(canonical_lang));
    const std::string display_hub =
        is_fh2 ? resolve_localized_text(active_fh2_hub_name(), active_fh2_hub_name()) : display_track_label;
    vm.set_string("hub_name", display_hub);

    const size_t tip_count = ui4_host.loading_tip_count();
    if (tip_count > 0u) {
      const size_t tip_idx = size_t(std::max(0.0, sim_time) / 8.0) % tip_count;
      const auto [tkey, bkey] = ui4_host.loading_tip_keys(tip_idx);
      auto resolve_tip = [&](std::string_view key) -> std::string {
        if (key.empty()) return {};
        if (auto resolved = loc.resolve(key); resolved && !resolved->empty()) return *resolved;
        if (!shift::catalog::StringTableResolver::is_unresolved_key(key)) return std::string(key);
        return {};
      };
      std::string tip_title = resolve_tip(tkey);
      std::string tip_body = resolve_tip(bkey);
      if (!tip_title.empty()) vm.set_string("loading_tip_title", std::move(tip_title));
      if (!tip_body.empty()) vm.set_string("loading_tip_body", std::move(tip_body));
    }
    if (fh2_logo_slot.valid) {
      vm.set_string("logo_tex_id", "E3/LogoMedium.xds");
    }

    int64_t credits = 0;
    int64_t xp = 0;
    int level = 1;
    if (fh2_session) {
      const auto hs = fh2_session->hud_summary();
      credits = hs.credits;
      xp = hs.driver_xp;
      level = hs.driver_level;
      const std::string eff_hub = !current_hub_name.empty() ? current_hub_name : hs.active_hub_name;
      vm.set_string("active_hub", eff_hub);
      vm.set_string("hub", eff_hub);
      vm.set_number("hubs_visited", float(hs.hubs_visited));
      vm.set_number("total_hubs", float(hs.total_hubs));
      vm.set_number("boards_smashed", float(hs.bonus_boards_smashed));
      vm.set_number("boards_total", float(hs.bonus_boards_total));
      vm.set_number("barns_collected", float(hs.barns_collected));
      vm.set_number("barns_total", float(hs.barns_total));
    } else if (is_fh2) {
      const std::string fallback_hub = active_fh2_hub_name();
      vm.set_string("active_hub", fallback_hub);
      vm.set_string("hub", fallback_hub);
    } else if (fm3_session) {
      credits = fm3_session->progression().credits();
      xp = fm3_session->progression().driver_xp();
      level = fm3_session->progression().driver_level();
    } else if (fm4_career) {
      credits = fm4_career->credits();
      xp = fm4_career->driver_xp();
      level = fm4_career->driver_level();
    }
    vm.set_number("credits", float(credits));
    vm.set_string("credits_text", std::to_string(credits) + " CR");
    vm.set_number("xp", float(xp));
    vm.set_string("xp_text", std::to_string(xp) + " XP");
    vm.set_number("level", float(level));
    vm.set_string("level_text", "LVL " + std::to_string(level));
    return vm;
  };

  auto update_field_fx = [&](float dt_sec) {
    if (field_fx.size() < total_cars) field_fx.resize(total_cars);
    for (size_t i = 0; i < total_cars && i < vehicles.size() && i < consumables.size(); ++i) {
      const float front_brake_c =
          float(0.5 * (consumables[i].tyres[0].brake_temp_c + consumables[i].tyres[1].brake_temp_c));
      const float rear_brake_c =
          float(0.5 * (consumables[i].tyres[2].brake_temp_c + consumables[i].tyres[3].brake_temp_c));
      field_fx[i] = MultiGameCameraRig::update_vehicle_effects(field_fx[i], *vehicles[i], front_brake_c, rear_brake_c,
                                                               float(has_tod ? tod_clock.hour() : cfg.hour), dt_sec);
    }
  };
  update_field_fx(0.0f);

  // Pillar 4 subsystems: Driving Assists, 3D Dynamic Braking Line, Multi-Car Rewind (15 s @ 20 Hz),
  // Pit-Stop fallback splines, Replay Director with TV Trackside Cams, and Live Photo Mode.
  DrivingAssistsConfig assists_cfg = assists_preset(cfg.assists_preset);
  if (!cfg.braking_line_mode.empty()) {
    assists_cfg.suggested_line = parse_braking_line_arg(cfg.braking_line_mode);
  } else {
    assists_cfg.suggested_line = SuggestedLineMode::kOff;
  }
  AssistTelemetry last_assist_tel{};
  if (!vehicles.empty()) {
    vehicles[0]->set_assists(assists_cfg.to_vehicle_assists());
  }
  if (racing_line) {
    sync_race_director_and_brains(director, brains, assists_cfg.ai_difficulty, /*rubberbanding=*/true);
  }

  std::vector<std::array<float, 3>> pit_in_spline;
  std::vector<std::array<float, 3>> pit_out_spline;
  if (racing_line && !showroom_mode) {
    build_fallback_pit_splines(*racing_line, pit_in_spline, pit_out_spline);
  }
  if (cfg.pit_demo && !pit_ctrls.empty()) {
    // Seed minor tyre wear & fuel burn so pit service telemetry shows a real pit stop.
    consumables[0].fuel_liters = std::max(8.0, consumables[0].fuel_capacity_liters * 0.35);
    for (auto& t : consumables[0].tyres) t.wear = 0.62;
    pit_ctrls[0].request_pit_entry();
  }

  MultiCarRewindBuffer rewind_buf;
  WaveDRewindSidecarRing rewind_sidecar;
  auto capture_rewind_sidecar_now = [&]() {
    return capture_fh2_rewind_sidecar(vfx_time, racing_line, director, brains, fh2_road_ai, fh2_h2h, fh2_skill_chain,
                                      showcase_dir.elapsed_sec());
  };
  auto restore_rewind_sidecar = [&](const WaveDRewindSidecarEntry* se) {
    restore_fh2_rewind_sidecar(se, racing_line, director, brains, fh2_road_ai, fh2_h2h, fh2_skill_chain);
  };
  auto reset_rewind_all = [&]() {
    rewind_buf.reset();
    rewind_sidecar.clear();
  };
  MultiGameReplayDirector replay_dir;
  if (racing_line && !showroom_mode) {
    std::vector<TracksideCameraPod> pods;
    const std::string tlo = lower_ascii(backend->manifest().world_name);
    std::vector<uint8_t> cam_xml_bytes;
    for (const std::string& cand : {std::string("media/tracks/") + tlo + "/tracksegcams.xml",
                                    std::string("media/tracks/") + tlo + "/ribbon_00/tracksegcams.xml"}) {
      if (vfs.read_file(cand, cam_xml_bytes, nullptr)) {
        pods = MultiGameReplayDirector::parse_track_seg_cams_xml(
            std::string_view(reinterpret_cast<const char*>(cam_xml_bytes.data()), cam_xml_bytes.size()));
        if (!pods.empty()) break;
      }
    }
    if (pods.empty()) {
      pods = MultiGameReplayDirector::build_trackside_tv_cameras(*racing_line, 210.0f);
    }
    replay_dir.set_track_cameras(std::move(pods));
    replay_dir.set_lap_length(float(racing_line->lap_length_m()));
  }

  MultiGamePhotoMode photo_mode;
  photo_mode.apply_preset(parse_photo_preset_arg(cfg.photo_preset));

  Fm4AutovistaController autovista;
  if (autovista_active) {
    autovista.reset(cfg.autovista_hotspot);
    std::printf("[%s] autovista: active hotspot='%s' slod=%d panels=H:%d/DL:%d/DR:%d/T:%d\n", badge.c_str(),
                autovista.active_hotspot_title(), car_stats.is_slod ? 1 : 0, car_stats.has_hood_mesh ? 1 : 0,
                car_stats.has_door_left_mesh ? 1 : 0, car_stats.has_door_right_mesh ? 1 : 0,
                car_stats.has_trunk_mesh ? 1 : 0);
  }

  // Pillar 5 / Option A: Interactive End-to-End Multi-Game Shell + Real Disc .str Localization
  // (Main Menu -> Event/Hub Picker -> Buy Cars / My Cars Garage -> Upgrade & Tuning -> Pre-Race -> Post-Race).
  MultiGameShell game_shell;
  RaceFlowController race_flow;
  std::string active_car_label = resolve_car_label(car_stats.media_name);

  auto build_autovista_specs = [&]() -> AutovistaVehicleSpecs {
    AutovistaVehicleSpecs sp{};
    sp.display_name = active_car_label;
    sp.make_name = shift::games::fm4::Fm4CareerSession::infer_make_from_car_media(car_stats.media_name);
    sp.year = 2012;
    sp.performance_index = 685;
    if (catalog) {
      std::string lookup_media = car_stats.media_name;
      if (lower_ascii(lookup_media).ends_with("_slod") && lookup_media.size() > 5u) {
        lookup_media.resize(lookup_media.size() - 5u);
      }
      if (const auto* cc = catalog->find_car_by_media(lookup_media)) {
        const std::string mk = resolve_make_label(cc->make_id, cc->media_name);
        if (!mk.empty()) sp.make_name = mk;
        if (cc->year > 1900) sp.year = int32_t(cc->year);
        if (cc->performance_index > 0) sp.performance_index = int32_t(cc->performance_index);
        if (cc->curb_weight > 400.0 && cc->curb_weight < 5000.0) {
          char wbuf[32];
          std::snprintf(wbuf, sizeof(wbuf), "%.0f KG", cc->curb_weight);
          sp.weight_label = wbuf;
        }
      }
    }
    sp.car_class = MultiGameShell::class_letter_for_pi(game_id, uint32_t(std::max(100, sp.performance_index)));
    if (sp.weight_label.empty()) sp.weight_label = "1495 KG";
    if (sp.power_label.empty()) {
      const int est_hp = std::clamp(220 + (sp.performance_index - 300), 180, 920);
      sp.power_label = std::to_string(est_hp) + " HP";
    }
    sp.is_slod = car_stats.is_slod;
    sp.has_hood_panel = car_stats.has_hood_mesh;
    sp.has_door_panels = car_stats.has_door_left_mesh || car_stats.has_door_right_mesh;
    sp.has_trunk_panel = car_stats.has_trunk_mesh;
    return sp;
  };

  auto sync_fm4_shell_context = [&]() {
    if (!fm4_career) return;
    ShellContext ctx = game_shell.context();
    ctx.fm4_world_tour_season = fm4_career->world_tour_season();
    ctx.fm4_world_tour_max_seasons = shift::games::fm4::Fm4CareerSession::kMaxSeason;
    const std::string mk = shift::games::fm4::Fm4CareerSession::infer_make_from_car_media(car_stats.media_name);
    ctx.fm4_affinity_make = mk;
    if (const auto* aff = fm4_career->manufacturer_affinity(mk)) {
      ctx.fm4_affinity_level = aff->level;
    }
    ctx.fm4_affinity_discount_pct = fm4_career->upgrade_discount_percent(mk);
    ctx.fm4_loyalty_imported = fm4_career->loyalty_imported();
    ctx.fm4_rivals_summary = fm4_career->rivals_summary_text();
    game_shell.set_context(ctx);
  };
  auto normalize_hub_key = [](std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (unsigned char c : s) {
      if (std::isalnum(c)) out.push_back(static_cast<char>(std::tolower(c)));
    }
    return out;
  };
  auto sync_fh2_map_selection_to_hub = [&](std::string_view hub_name) {
    if (!is_fh2 || hub_name.empty()) return;
    const std::string target_key = normalize_hub_key(hub_name);
    if (target_key.empty()) return;
    for (int hi = 0; hi < 6; ++hi) {
      const char* candidate = MultiGameUi4Host::fh2_map_hub_name(hi);
      if (candidate && normalize_hub_key(candidate) == target_key) {
        ui4_host.fh2_map_state().selected_hub_idx = hi;
        return;
      }
    }
  };
  auto sync_fh2_shell_and_map_state = [&](std::string_view wheelspin_label_override = {}) {
    if (!is_fh2) return;
    if (fh2_session) {
      const auto hs = fh2_session->hud_summary();
      const auto& prog = fh2_session->progression();
      const auto& col = fh2_session->collectibles();
      ShellContext ctx = game_shell.context();
      std::string raw_wb = !hs.wristband_name.empty() ? hs.wristband_name : prog.wristband_name();
      std::string resolved_wb = loc.resolve(raw_wb).value_or(raw_wb);
      if (resolved_wb.empty() || resolved_wb.rfind("_&", 0) == 0) {
        static constexpr std::array<const char*, 7> kWbNames = {
            "Yellow Wristband", "Green Wristband",  "Blue Wristband", "Pink Wristband",
            "Orange Wristband", "Purple Wristband", "Gold Wristband",
        };
        const size_t widx = size_t(std::clamp(prog.wristband_tier(), 0, int(kWbNames.size() - 1)));
        resolved_wb = kWbNames[widx];
      }
      ctx.fh2_wristband_name = resolved_wb;
      ctx.fh2_skill_points = prog.skill_points();
      ctx.fh2_pending_wheelspins = prog.pending_wheelspins();
      ctx.fh2_perks_mask = prog.perks().unlocked_mask();
      ctx.fh2_bucket_lists_done = hs.bucket_lists_completed;
      ctx.fh2_bucket_lists_total = hs.bucket_lists_total;
      ctx.fh2_championships_done = hs.championships_completed;
      if (!wheelspin_label_override.empty()) {
        ctx.fh2_last_wheelspin_label = std::string(wheelspin_label_override);
      }
      game_shell.set_context(ctx);

      auto& ms = ui4_host.fh2_map_state();
      const int64_t ft_cost = fh2_session->fast_travel_cost_cr();
      const bool ft_free = (ft_cost <= 0) || (hs.fast_travel_boards_smashed >= 50);
      ms.fast_travel_free = ft_free;
      ms.fast_travel_cost_cr = ft_free ? 0 : ft_cost;
    } else if (!wheelspin_label_override.empty()) {
      ShellContext ctx = game_shell.context();
      ctx.fh2_last_wheelspin_label = std::string(wheelspin_label_override);
      game_shell.set_context(ctx);
    }
  };
  auto populate_fh2_shell_career_events = [&]() {
    if (!is_fh2 || !fh2_session) return;
    const auto& cat = fh2_session->catalog();
    std::vector<Fh2CareerEventRow> rows;
    rows.reserve(cat.championships.size() + cat.hubs.size() + std::min<size_t>(cat.bucket_lists.size(), 30u) + 8u);

    // 1. 6 Hub Championships + Horizon Finale
    const auto& done_champs = fh2_session->road_trip().completed_championship_ids();
    for (const auto& ch : cat.championships) {
      Fh2CareerEventRow row{};
      row.mode = "championship";
      row.id = ch.id;
      row.category = "CHAMPIONSHIP";
      row.title = resolve_localized_text(ch.name, ch.name);
      std::string hub_label = "SOUTHERN EUROPE";
      if (const auto* hub = cat.find_hub_by_id(ch.hub_id)) {
        hub_label = upper_ascii(resolve_localized_text(hub->display_name, hub->display_name));
      }
      std::string bucket_label = "OPEN CLASS";
      if (const auto* b = cat.find_bucket(ch.car_bucket_id); b && !b->name.empty()) {
        bucket_label = upper_ascii(resolve_localized_text(b->name, b->name));
      }
      char sub[128];
      std::snprintf(sub, sizeof(sub), "%s // %zu STAGES // %s", hub_label.c_str(),
                    std::max<size_t>(1u, ch.stages.size()), bucket_label.c_str());
      row.subtitle = sub;
      row.reward_text = format_comma_int(int(ch.championship_bonus_credits)) + " CR";
      row.completed = (done_champs.count(ch.id) > 0);
      rows.push_back(std::move(row));
    }

    // 2. 6 Horizon Road Trips
    const auto& hub_prog = fh2_session->road_trip().hub_progress();
    for (size_t hi = 0; hi < cat.hubs.size(); ++hi) {
      const auto& hub = cat.hubs[hi];
      Fh2CareerEventRow row{};
      row.mode = "roadtrip";
      row.id = int64_t(hi);
      row.category = "ROAD TRIP";
      const std::string hub_disp = resolve_localized_text(hub.display_name, hub.display_name);
      row.title = "Road Trip: " + hub_disp;
      row.subtitle = upper_ascii(hub_disp) + " // CONVOY GPS // HORIZON HUB";
      row.reward_text = "1,500 XP";
      row.completed = (hi < hub_prog.size() && hub_prog[hi].visited);
      rows.push_back(std::move(row));
    }

    // 3. Top 30 Bucket Lists
    const size_t bl_limit = std::min<size_t>(cat.bucket_lists.size(), 30u);
    for (size_t bi = 0; bi < bl_limit; ++bi) {
      const auto& bl = cat.bucket_lists[bi];
      Fh2CareerEventRow row{};
      row.mode = "bucketlist";
      row.id = int64_t(bl.id);
      row.category = "BUCKET LIST";
      row.title = resolve_localized_text(bl.name, bl.name);
      const char* obj_tag = "SPEED";
      switch (bl.objective) {
        case shift::games::fh2::Fh2BucketListObjective::kSpeed: obj_tag = "SPEED TARGET"; break;
        case shift::games::fh2::Fh2BucketListObjective::kSkillScore: obj_tag = "SKILL SCORE"; break;
        case shift::games::fh2::Fh2BucketListObjective::kTimeToDestination: obj_tag = "TIME RUN"; break;
        case shift::games::fh2::Fh2BucketListObjective::kDrift: obj_tag = "DRIFT SCORE"; break;
        case shift::games::fh2::Fh2BucketListObjective::kNearMiss: obj_tag = "NEAR MISS"; break;
      }
      std::string car_lbl = resolve_car_label(bl.hero_car_media);
      if (car_lbl.empty()) car_lbl = bl.hero_car_media;
      car_lbl = upper_ascii(car_lbl);
      char sub[144];
      std::snprintf(sub, sizeof(sub), "%s // %s // %.0FS", car_lbl.c_str(), obj_tag, bl.time_limit_s);
      row.subtitle = sub;
      row.reward_text = format_comma_int(int(bl.reward_credits)) + " CR";
      row.completed = fh2_session->bucket_list().is_completed(bl.id);
      rows.push_back(std::move(row));
    }

    // 4. All 6 retail Horizon Showcases (from airborne_challenges.xml / Showcase Director)
    const auto& sc_events = showcase_dir.events();
    const size_t sc_limit = std::min<size_t>(sc_events.size(), 6u);
    for (size_t si = 0; si < sc_limit; ++si) {
      const auto& sc = sc_events[si];
      Fh2CareerEventRow row{};
      row.mode = "showcase";
      row.id = int64_t(sc.id);
      row.category = "SHOWCASE";
      row.title = resolve_localized_text(sc.title, sc.title);
      const std::string hub_u = upper_ascii(resolve_localized_text(sc.hub, sc.hub));
      const std::string riv_u = upper_ascii(resolve_localized_text(sc.rival_vehicle, sc.rival_vehicle));
      row.subtitle = hub_u + " // VS " + riv_u;
      row.reward_text = format_comma_int(int(sc.reward_cr)) + " CR";
      row.completed = (fh2_completed_showcases.count(sc.id) > 0) ||
                      (sc.event_id > 0 && fh2_completed_showcases.count(sc.event_id) > 0);
      rows.push_back(std::move(row));
    }

    // 5. Horizon Car Meet at active hub
    {
      Fh2CareerEventRow row{};
      row.mode = "carmeet";
      row.id = 0;
      row.category = "CAR MEET";
      row.title = "Horizon Car Meet (" + resolve_localized_text(active_fh2_hub_name(), active_fh2_hub_name()) + ")";
      row.subtitle = "6 SHOWCASE CARS // SHOWDOWN & DRAG";
      row.reward_text = "10,000 CR";
      row.completed = fh2_session->car_meets().in_car_meet();
      rows.push_back(std::move(row));
    }

    // 6. Fast & Furious standalone campaign events when mounted on F&F edition
    for (const auto& fev : fh2_session->fnf_events()) {
      Fh2CareerEventRow row{};
      row.mode = "fnf";
      row.id = int64_t(fev.index);
      row.category = "FAST & FURIOUS";
      row.title = fev.title;
      row.subtitle = upper_ascii(fev.objective);
      row.reward_text = format_comma_int(int(fev.reward_cr)) + " CR";
      row.completed = fev.completed;
      rows.push_back(std::move(row));
    }

    game_shell.set_fh2_career_events(std::move(rows));
  };

  auto populate_fh2_shell_starter_options = [&]() {
    if (!is_fh2 || !fh2_session) return;
    const auto& src = fh2_session->opening().starter_options();
    std::vector<Fh2StarterOption> opts;
    opts.reserve(src.size());
    for (size_t i = 0; i < src.size(); ++i) {
      Fh2StarterOption o{};
      o.media_name = src[i].media_name;
      o.display_name = resolve_car_label(src[i].media_name);
      if (o.display_name.empty()) o.display_name = src[i].display_name;
      if (catalog) {
        if (const auto* cc = catalog->find_car_by_media(src[i].media_name)) {
          o.make_name = resolve_make_label(cc->make_id, cc->media_name);
        }
      }
      if (o.make_name.empty()) o.make_name = resolve_localized_text(src[i].make_name, src[i].make_name);
      o.year = src[i].year;
      o.pi = src[i].pi;
      o.class_letter = src[i].class_letter;
      if (i == 0u) o.desc = "CLASSIC AMERICAN V8 MUSCLE - REAR-WHEEL DRIVE";
      else if (i == 1u) o.desc = "TWIN-TURBO GERMAN ROADSTER - BALANCED HANDLING";
      else o.desc = "LEGENDARY JDM GRAND TOURER - HIGH-RPM BOOST";
      opts.push_back(std::move(o));
    }
    game_shell.set_fh2_starter_options(std::move(opts));
  };

  auto populate_fh2_shell_barn_finds = [&]() {
    if (!is_fh2 || !fh2_session) return;
    const auto& defs = fh2_session->collectibles().barn_defs();
    const auto& states = fh2_session->collectibles().barn_states();
    const auto& hubs = fh2_session->catalog().hubs;
    std::vector<Fh2BarnFindRow> rows;
    rows.reserve(defs.size());
    for (size_t i = 0; i < defs.size(); ++i) {
      const auto& d = defs[i];
      const auto st = (i < states.size()) ? states[i].state : shift::games::fh2::Fh2BarnState::kNotSpawned;
      const double prog_m = (i < states.size()) ? states[i].restore_progress_m : 0.0;
      Fh2BarnFindRow r{};
      r.index = d.id;
      r.name = resolve_car_label(d.car_media);
      if (r.name.empty()) r.name = d.car_name;
      r.car_media = d.car_media;
      std::string nearest_hub = "Southern Europe";
      double best_d = 1e30;
      for (const auto& h : hubs) {
        const double hd = std::hypot(d.position[0] - h.position[0], d.position[2] - h.position[2]);
        if (hd < best_d) {
          best_d = hd;
          nearest_hub = resolve_localized_text(h.display_name, h.display_name);
        }
      }
      r.hub_name = nearest_hub;
      r.discovered = (static_cast<int>(st) >= static_cast<int>(shift::games::fh2::Fh2BarnState::kFound));
      r.restored = (st == shift::games::fh2::Fh2BarnState::kReady || st == shift::games::fh2::Fh2BarnState::kCollected);
      r.claimed = (st == shift::games::fh2::Fh2BarnState::kCollected);
      if (r.restored) {
        r.restore_pct = 100.0f;
      } else if (st == shift::games::fh2::Fh2BarnState::kRestoring || st == shift::games::fh2::Fh2BarnState::kFound) {
        r.restore_pct = float(std::clamp((prog_m / std::max(1.0, d.restore_distance_m)) * 100.0, 0.0, 99.0));
      } else {
        r.restore_pct = 0.0f;
      }
      rows.push_back(std::move(r));
    }
    game_shell.set_fh2_barn_finds(std::move(rows));
  };
  auto populate_fh2_shell_perks = [&]() {
    if (!is_fh2 || !fh2_session) return;
    const auto& src = fh2_session->progression().perks().perks();
    std::vector<ShellFh2PerkEntry> out;
    out.reserve(src.size());
    for (const auto& p : src) {
      ShellFh2PerkEntry e{};
      e.id = p.id;
      e.row = p.row;
      e.col = p.col;
      e.cost_sp = std::max(1, p.skill_point_cost);
      e.title = resolve_localized_text(p.name, p.name);
      e.desc = resolve_localized_text(p.description, p.description);
      out.push_back(std::move(e));
    }
    game_shell.set_fh2_perks(std::move(out));
  };
  auto sync_fh2_garage_ownership_to_shell = [&]() {
    if (!is_fh2 || !fh2_session) return;
    const size_t n = game_shell.catalog_car_count();
    if (n == 0u) return;
    const std::string cur_active_media = game_shell.active_car_media();
    bool any_change = false;
    std::vector<ShellCarEntry> updated;
    updated.reserve(n);
    for (size_t i = 0; i < n; ++i) {
      const ShellCarEntry* c = game_shell.catalog_car(i);
      if (!c) continue;
      ShellCarEntry copy = *c;
      if (!copy.owned) {
        for (const auto& gc : fh2_session->garage().cars) {
          if (gc.car_id == int64_t(copy.ordinal)) {
            copy.owned = true;
            any_change = true;
            break;
          }
        }
      }
      updated.push_back(std::move(copy));
    }
    if (!any_change) return;
    // Keep active car first so set_catalog_cars preserves active_car_idx_ cleanly.
    if (!cur_active_media.empty()) {
      for (size_t i = 1; i < updated.size(); ++i) {
        if (lower_ascii(updated[i].media_name) == lower_ascii(cur_active_media)) {
          std::swap(updated[0], updated[i]);
          break;
        }
      }
    }
    game_shell.set_catalog_cars(std::move(updated));
  };
  uint64_t last_fh2_shell_credits = 0;
  {
    uint64_t start_cr = 150000;
    uint32_t start_lv = 1;
    uint64_t start_xp = 0;
    if (fm3_session) {
      start_cr = std::max<uint64_t>(start_cr, uint64_t(std::max<int64_t>(0, fm3_session->progression().credits())));
      start_lv = std::max<uint32_t>(1u, uint32_t(std::max(1, fm3_session->progression().driver_level())));
      start_xp = uint64_t(std::max<int64_t>(0, fm3_session->progression().driver_xp()));
    } else if (fh2_session) {
      const auto hs = fh2_session->hud_summary();
      start_cr = uint64_t(std::max<int64_t>(0, hs.credits));
      start_lv = std::max<uint32_t>(1u, uint32_t(std::max(1, hs.driver_level)));
      start_xp = uint64_t(std::max<int64_t>(0, hs.driver_xp));
      last_fh2_shell_credits = start_cr;
    } else if (fm4_career) {
      start_cr = std::max<uint64_t>(start_cr, uint64_t(std::max<int64_t>(0, fm4_career->credits())));
      start_lv = std::max<uint32_t>(1u, uint32_t(std::max(1, fm4_career->driver_level())));
      start_xp = uint64_t(std::max<int64_t>(0, fm4_career->driver_xp()));
    }
    game_shell.init(game_id, badge, start_cr, start_lv, start_xp);
    sync_fm4_shell_context();
    sync_fh2_shell_and_map_state();
    sync_fh2_map_selection_to_hub(active_fh2_hub_name());

    constexpr size_t kMaxShellCars = 600u;
    std::vector<ShellCarEntry> shell_cars;
    const std::string active_media_lo = lower_ascii(car_stats.media_name);
    if (catalog) {
      shell_cars.reserve(std::min<size_t>(catalog->cars().size(), kMaxShellCars));
      for (const auto& c : catalog->cars()) {
        if (c.media_name.empty()) continue;
        const std::string media_lo = lower_ascii(c.media_name);
        if (media_lo == "null") continue;
        const bool is_active = (media_lo == active_media_lo);
        if (!is_active && (!c.selectable || !c.drivable)) continue;
        if (!is_active && shell_cars.size() >= kMaxShellCars) continue;
        if (!is_third_party) {
          const std::string zp = "media/cars/" + media_lo + ".zip";
          if (!vfs.exists(zp)) continue;
        }
        ShellCarEntry e{};
        e.ordinal = c.id;
        e.media_name = c.media_name;
        const auto* mk = catalog->find_make(c.make_id);
        const std::string_view raw_mk = mk ? std::string_view(mk->display_name) : std::string_view{};
        e.display_name = loc.resolve_car_name(c.display_name, c.media_name, raw_mk);
        e.make_name = resolve_make_label(c.make_id, c.media_name);
        e.year = c.year > 1900 ? c.year : 2008;
        e.base_pi = c.performance_index >= 100
                        ? std::clamp(int(c.performance_index), 100, 999)
                        : (c.performance_index > 50 ? c.performance_index : (is_active ? 685 : 550));
        e.current_pi = e.base_pi;
        e.class_letter = MultiGameShell::class_letter_for_pi(game_id, e.current_pi);
        e.price_cr = c.base_cost > 0 ? uint64_t(c.base_cost) : uint64_t(std::max(12000, e.base_pi * 120));
        bool owned_in_fh2_garage = false;
        if (fh2_session) {
          for (const auto& gc : fh2_session->garage().cars) {
            if (gc.car_id == int64_t(c.id)) {
              owned_in_fh2_garage = true;
              break;
            }
          }
        }
        e.owned = is_active || owned_in_fh2_garage || shell_cars.size() < 4;
        if (c.has_ratings) {
          for (size_t ri = 0; ri < 5u; ++ri) {
            e.stats_0_10[ri] = std::clamp(c.ratings_0_10[ri], 0.5f, 10.0f);
          }
        } else {
          const float norm_pi = std::clamp(float(e.base_pi) / 999.0f, 0.25f, 0.99f);
          e.stats_0_10 = {std::clamp(norm_pi * 9.8f, 3.0f, 10.0f), std::clamp(norm_pi * 9.3f + 0.3f, 3.2f, 10.0f),
                          std::clamp(norm_pi * 9.6f + 0.2f, 3.0f, 10.0f), std::clamp(norm_pi * 9.0f + 0.4f, 3.0f, 10.0f),
                          std::clamp(norm_pi * 9.1f + 0.5f, 3.2f, 10.0f)};
        }
        if (is_active) {
          shell_cars.insert(shell_cars.begin(), std::move(e));
        } else {
          shell_cars.push_back(std::move(e));
        }
      }
    }
    if (shell_cars.empty()) {
      ShellCarEntry e{};
      e.media_name = car_stats.media_name;
      e.display_name = active_car_label;
      e.make_name = loc.resolve_make_name({}, car_stats.media_name);
      e.year = 2009;
      e.base_pi = 885;
      e.current_pi = 885;
      e.class_letter = MultiGameShell::class_letter_for_pi(game_id, e.current_pi);
      e.price_cr = 120000;
      e.owned = true;
      shell_cars.push_back(std::move(e));
    }
    game_shell.set_catalog_cars(std::move(shell_cars));

    auto resolve_track_title = [&](std::string_view media_stem, std::string_view fallback) -> std::string {
      if (catalog && loc.table_count() > 0) {
        const std::string slo = lower_ascii(media_stem);
        for (const auto& t : catalog->tracks()) {
          if (lower_ascii(t.media_name) == slo || lower_ascii(t.short_name) == slo) {
            return loc.resolve_track_or_event_name(t.display_name, fallback);
          }
        }
      }
      return std::string(fallback);
    };

    std::vector<ShellEventEntry> shell_events;
    if (is_fh2) {
      shell_events = {
          {"fh2_nice", "Cote d'Azur Coastal Road Trip", "Nice Massena - 6.4 km - Class A", "Nice", 1, 18000, 1850, false},
          {"fh2_sisteron", "Sisteron Alpine Championship", "Sisteron - 4 Stages - Class S1", "Sisteron", 3, 25000, 2400, false},
          {"fh2_montellino", "Montellino Vineyard Sprint", "Montellino - Cross Country - Class A", "Montellino", 1, 20000, 2100, false},
          {"fh2_castelletto", "Castelletto Harbour Circuit", "Castelletto - 3 Laps - Class S1", "Castelletto", 3, 22000, 2200, false},
          {"fh2_sangiovanni", "San Giovanni Hillclimb", "San Giovanni - Point to Point - Class S2", "SanGiovanni", 1, 28000, 2750, false},
          {"fh2_saintmartin", "Saint-Martin Bucket List #1", "Saint-Martin - Speed Challenge", "SaintMartin", 1, 15000, 1600, false},
      };
    } else if (is_fm4 && fm4_career) {
      const std::string mk = shift::games::fm4::Fm4CareerSession::infer_make_from_car_media(car_stats.media_name);
      int32_t cls = 5;
      if (const auto* cc = catalog->find_car_by_media(car_stats.media_name); cc && cc->class_id > 0) {
        cls = cc->class_id;
      }
      const auto wt_cards = fm4_career->build_adaptive_event_cards(cls, mk);
      for (const auto& card : wt_cards) {
        ShellEventEntry se{};
        se.id = card.event_id;
        se.title = card.title;
        char sub[128];
        std::snprintf(sub, sizeof(sub), "%s - %s - %u Laps - +%lld Affinity XP", card.category.c_str(),
                      card.track_display.c_str(), card.laps, static_cast<long long>(card.affinity_xp_reward));
        se.subtitle = sub;
        se.world_or_hub = card.track_media;
        se.laps = card.laps;
        se.reward_cr = uint64_t(std::max<int64_t>(1000, card.base_cr_payout));
        se.reward_xp = uint32_t(std::max<int64_t>(250, card.driver_xp_reward));
        se.completed = (fm4_career->event_medal(card.event_id) != shift::games::fm4::Fm4EventMedal::kNone);
        shell_events.push_back(std::move(se));
      }
      for (const auto& rv : fm4_career->rivals_events()) {
        if (shell_events.size() >= 6u) break;
        const auto* ar = fm4_career->active_rival(rv.event_id);
        ShellEventEntry se{};
        se.id = rv.event_id;
        se.title = "RIVALS: " + rv.title;
        char sub[128];
        if (ar) {
          std::snprintf(sub, sizeof(sub), "Beat %s (%.2fs Clean) - Bounty %lld CR", ar->driver_tag.c_str(),
                        ar->lap_time_s, static_cast<long long>(ar->bounty_cr));
        } else {
          std::snprintf(sub, sizeof(sub), "Rivals Ladder Cleared (%d beaten)", rv.rivals_beaten);
        }
        se.subtitle = sub;
        se.world_or_hub = rv.track_media;
        se.laps = 2u;
        se.reward_cr = ar ? uint64_t(std::max<int64_t>(1000, ar->bounty_cr)) : 12000u;
        se.reward_xp = 1500u;
        se.completed = (rv.rivals_beaten > 0);
        shell_events.push_back(std::move(se));
      }
    } else {
      const std::string t_laguna = resolve_track_title("LagunaSeca", "Laguna Seca");
      const std::string t_maple = resolve_track_title("MapleValley", "Maple Valley");
      const std::string t_lemans = resolve_track_title("LeMans", "Le Mans");
      const std::string t_tsukuba = resolve_track_title("Tsukuba", "Tsukuba");
      const std::string t_fujimi = resolve_track_title("FujimiKaido", "Fujimi Kaido");
      shell_events = {
          {"fm3_laguna", t_laguna + " Endurance Cup", t_laguna + " - 3 Laps - Class R2", "LagunaSeca", 3, 18500, 1650, false},
          {"fm3_maple", t_maple + " GT Championship", t_maple + " - 3 Laps - Class A", "MapleValley", 3, 14500, 1350, false},
          {"fm3_lemans", t_lemans + " Prototype Cup", t_lemans + " - 2 Laps - Class R1", "LeMans", 2, 32000, 2800, false},
          {"fm3_tsukuba", t_tsukuba + " Clubman Sprint", t_tsukuba + " - 4 Laps - Class B", "Tsukuba", 4, 11000, 1150, false},
          {"fm3_fujimi", t_fujimi + " Mountain Touge", t_fujimi + " - Stage - Class S", "FujimiKaido", 1, 26000, 2400, false},
      };
    }
    game_shell.set_events(std::move(shell_events));
    if (is_fh2 && fh2_session) {
      populate_fh2_shell_career_events();
      populate_fh2_shell_starter_options();
      populate_fh2_shell_barn_finds();
      populate_fh2_shell_perks();
    }
    game_shell.set_tuning(tuning);
    game_shell.set_assists(assists_cfg);
    populate_shell_upgrades_for_car(catalog.get(), car_stats.media_name, game_shell);

    const std::string init_title =
        is_fh2 ? "Cote d'Azur Championship - Stage 1" : (resolve_track_title(track_label, track_label) + " Grand Prix");
    race_flow.start_race(init_title, 3u, 18500u, 1850u, /*countdown=*/false);
    race_flow.step(0.0, 1u, false, 1u, uint32_t(std::max<size_t>(total_cars, 4u)), 82.47, true);
    const std::vector<std::string> init_standings = {
        "1. PLAYER  (" + active_car_label + ")  1:22.47",
        "2. M. ROSSI  (Porsche 962c)  +0.84s",
        "3. K. TAKAHASHI  (Audi R10 TDI)  +1.92s",
        "4. L. MULLER  (Peugeot 908)  +3.15s",
    };
    game_shell.set_post_race(
        race_flow.build_post_race_summary(assists_cfg, start_lv, start_xp, 2u, init_standings));
    race_flow.reset();

    // Probe real disc Livery.zip vinyl shape names for the interactive Livery Editor badge (UI-17 / FM3-30).
    if (!is_third_party) {
      std::vector<std::string> disc_shapes;
      for (const std::string& lv_path : {"media/livery.zip", "media/ui/livery.zip", "media/cars/livery.zip"}) {
        std::vector<uint8_t> lv_bytes;
        if (vfs.read_file(lv_path, lv_bytes, nullptr)) {
          std::vector<shift::vfs::ZipMemberInfo> members;
          if (shift::vfs::list_zip_members_from_bytes(lv_bytes, members, nullptr)) {
            for (const auto& m : members) {
              if (disc_shapes.size() >= 64) break;
              if (!m.name.empty() && m.name.back() != '/') disc_shapes.push_back(m.name);
            }
          }
          if (!disc_shapes.empty()) break;
        }
      }
      if (!disc_shapes.empty()) {
        game_shell.set_disc_vinyl_shapes(std::move(disc_shapes));
      }
    }

    if (!cfg.menu_screen.empty()) {
      const std::string menu_lo = lower_ascii(cfg.menu_screen);
      if (menu_lo == "starter" || menu_lo == "startercar" || menu_lo == "starter_car") {
        game_shell.open_starter_car_picker();
      } else {
        game_shell.open_from_arg(cfg.menu_screen);
      }
      std::printf("[%s] shell: opened %s (car='%s')\n", badge.c_str(),
                  MultiGameShell::screen_name(game_shell.active_screen()), active_car_label.c_str());
      if (game_shell.active_screen() == ShellScreen::kLiveryEditor) {
        cars::LiveryCompositor comp;
        cars::LiveryCanvas canvas;
        std::string lerr;
        if (comp.composite(game_shell.livery_document(), 1024u, canvas, /*apply_seam_bleed=*/true,
                           /*full_uv_mode=*/true)) {
          if (gpu_host.set_car_livery_rgba(player_asset_idx, canvas.rgba, canvas.width, canvas.height, lerr)) {
            car_paints[0] = game_shell.livery_document().base_paint_rgb;
            std::printf("[%s] livery-editor: initial rebake layers=%u %ux%u (%.2fms)\n", badge.c_str(),
                        canvas.layers_composited, canvas.width, canvas.height, canvas.compose_ms);
          }
        }
      }
    }
  }

  // Strictly lazy real disc .xds artwork (title logo, car thumbnails, manufacturer badges) for MultiGameShell.
  // Only resolves the active car and the visible garage/autoshow slice (respecting make & owned filters)
  // so 216+ car catalogs boot in <1 s and never overflow the 2048x2048 GPU UI atlas region.
  std::vector<bool> shell_art_loaded(game_shell.catalog_car_count(), false);
  size_t last_shell_atlas_count = 0;
  auto ensure_fh2_title_logo = [&]() {
    if (!is_fh2) return;
    const Ui4AtlasSlot logo_slot = ui_bridge.resolve_horizon_sprite(&renderer, vfs, "E3/LogoMedium.xds", 256);
    if (logo_slot.valid && logo_slot.h > 0) {
      fh2_logo_slot = logo_slot;
      game_shell.set_title_logo(logo_slot.uv, float(logo_slot.w) / float(logo_slot.h));
    }
  };
  auto ensure_shell_car_artwork = [&](size_t idx) -> bool {
    if (is_third_party || idx >= game_shell.catalog_car_count()) return false;
    if (idx >= shell_art_loaded.size()) shell_art_loaded.resize(game_shell.catalog_car_count(), false);
    if (shell_art_loaded[idx]) return false;
    const size_t before_count = ui_bridge.cached_texture_count();
    shell_art_loaded[idx] = true;
    const ShellCarEntry* car = game_shell.catalog_car(idx);
    if (!car) return false;
    const Ui4AtlasSlot thumb = ui_bridge.resolve_car_thumbnail(&renderer, vfs, car->ordinal, car->media_name, 256);
    const Ui4AtlasSlot make_logo = ui_bridge.resolve_manufacturer_logo(&renderer, vfs, car->make_name, 128);
    game_shell.set_car_artwork(idx, thumb.uv, thumb.valid, make_logo.uv, make_logo.valid);
    const size_t after_count = ui_bridge.cached_texture_count();
    const bool evicted = (after_count < before_count) || (after_count < last_shell_atlas_count);
    last_shell_atlas_count = after_count;
    return evicted;
  };
  auto ensure_shell_visible_artwork = [&]() {
    if (is_third_party) return;
    const size_t total = game_shell.catalog_car_count();
    if (total == 0) return;

    auto resolve_visible_pass = [&]() -> bool {
      bool evicted = false;
      if (ui_bridge.cached_texture_count() < last_shell_atlas_count) {
        std::fill(shell_art_loaded.begin(), shell_art_loaded.end(), false);
        ensure_fh2_title_logo();
        last_shell_atlas_count = ui_bridge.cached_texture_count();
      }

      if (const ShellCarEntry* active = game_shell.active_car()) {
        const std::string active_lo = lower_ascii(active->media_name);
        for (size_t i = 0; i < total; ++i) {
          if (const ShellCarEntry* c = game_shell.catalog_car(i); c && lower_ascii(c->media_name) == active_lo) {
            if (ensure_shell_car_artwork(i)) evicted = true;
            break;
          }
        }
      } else {
        if (ensure_shell_car_artwork(0)) evicted = true;
      }

      const ShellScreen scr = game_shell.active_screen();
      if (scr == ShellScreen::kGarage || scr == ShellScreen::kMainMenu) {
        auto norm_shell_make = [](std::string_view s) {
          std::string out;
          out.reserve(s.size());
          for (char ch : s) {
            const unsigned char uc = static_cast<unsigned char>(ch);
            if (ch == '|') {
              out.push_back('-');
            } else if (ch == '\t' || ch == '\r' || ch == '\n') {
              out.push_back(' ');
            } else if (uc >= 32u && uc <= 126u) {
              if (ch == '~' || ch == '^' || ch == '`') out.push_back('-');
              else if (ch == '{' || ch == '}') out.push_back(' ');
              else out.push_back(static_cast<char>(std::toupper(uc)));
            }
          }
          return out;
        };
        const std::string make_filter = game_shell.garage_make_filter();
        const bool filter_active = (!make_filter.empty() && make_filter != "ALL");
        const bool owned_only = !game_shell.garage_buy_mode();
        auto matches_make = [&](const ShellCarEntry& c) {
          if (!filter_active) return true;
          return norm_shell_make(c.make_name) == make_filter;
        };

        std::vector<size_t> vis;
        vis.reserve(total);
        if (owned_only) {
          for (size_t i = 0; i < total; ++i) {
            if (const ShellCarEntry* c = game_shell.catalog_car(i); c && c->owned && matches_make(*c)) {
              vis.push_back(i);
            }
          }
        }
        if (vis.empty() && (!owned_only || !filter_active)) {
          for (size_t i = 0; i < total; ++i) {
            if (const ShellCarEntry* c = game_shell.catalog_car(i); c && matches_make(*c)) {
              vis.push_back(i);
            }
          }
        }
        if (!vis.empty()) {
          const size_t cur = std::min(game_shell.garage_cursor(), vis.size() - 1u);
          const size_t lo = (cur > 4u) ? (cur - 4u) : 0u;
          const size_t hi = std::min(vis.size(), cur + 9u);
          for (size_t vi = lo; vi < hi; ++vi) {
            if (ensure_shell_car_artwork(vis[vi])) evicted = true;
          }
        }
      } else if (scr == ShellScreen::kStarterCar) {
        for (const auto& opt : game_shell.fh2_starter_options()) {
          const std::string opt_lo = lower_ascii(opt.media_name);
          for (size_t i = 0; i < total; ++i) {
            if (const ShellCarEntry* c = game_shell.catalog_car(i); c && lower_ascii(c->media_name) == opt_lo) {
              if (ensure_shell_car_artwork(i)) evicted = true;
              break;
            }
          }
        }
      }
      return evicted;
    };

    if (resolve_visible_pass()) {
      // Atlas shelf wrapped during this pass: invalidate cached flags and re-resolve only the visible slice.
      std::fill(shell_art_loaded.begin(), shell_art_loaded.end(), false);
      ensure_fh2_title_logo();
      last_shell_atlas_count = ui_bridge.cached_texture_count();
      (void)resolve_visible_pass();
    }
  };
  if (is_fh2) {
    ensure_fh2_title_logo();
  }
  if (!is_third_party) {
    last_shell_atlas_count = ui_bridge.cached_texture_count();
    ensure_shell_visible_artwork();
  }

  auto snapshot_vehicles_vec = [&]() {
    std::vector<drive::Vehicle> out;
    out.reserve(total_cars);
    for (size_t i = 0; i < total_cars; ++i) out.push_back(*vehicles[i]);
    return out;
  };
  auto restore_vehicles_vec = [&](const std::vector<drive::Vehicle>& src) {
    const size_t n = std::min(total_cars, src.size());
    for (size_t i = 0; i < n; ++i) *vehicles[i] = src[i];
  };
  auto step_field = [&](bool interactive_player, const drive::Input& player_in) {
    const bool sim_damage_enabled = (assists_cfg.damage_mode == DamageMode::kSimulation);
    if (!sim_damage_enabled) {
      std::fill(car_sim_damage.begin(), car_sim_damage.end(), assists_cfg.to_damage_mods_baseline());
      fh2_h2h_rival_sim_damage = assists_cfg.to_damage_mods_baseline();
    }
    if (racing_line) sync_race_director_and_brains(director, brains, assists_cfg.ai_difficulty, true);
    const traffic::Roads* fh2_roads_ptr =
        (is_fh2 && fh2_session && fh2_session->navigation().ready()) ? &fh2_session->navigation().roads() : nullptr;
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
        last_assist_tel = apply_driving_assists(assists_cfg, *vehicles[0], racing_line, in);
      } else if (i < brains.size() && brains[i]) {
        in = brains[i]->compute_input(i, *vehicles[i], const_ptrs, &consumables[i], &pit_ctrls[i],
                                      drive::Vehicle::kStep);
        if (i == 0) {
          last_assist_tel = apply_driving_assists(assists_cfg, *vehicles[0], racing_line, in);
        }
      } else {
        in.throttle = 0.85;
      }

      if (!pit_in_spline.empty() && pit_ctrls[i].state != drive::PitState::kOnTrack) {
        drive::Input pit_in{};
        if (pit_ctrls[i].step(*vehicles[i], consumables[i], tuning, pit_in_spline, pit_out_spline,
                              drive::Vehicle::kStep, pit_in)) {
          in = pit_in;
        }
      }

      if (handling_policy.enable_drafting && total_cars > 1) {
        vehicles[i]->set_draft(drive::compute_field_draft(i, const_ptrs));
      }
      if (i == 0) {
        vehicles[0]->set_assists(assists_cfg.to_vehicle_assists());
      }
      apply_offroad_surface_mods_to_vehicle(
          *vehicles[i], surface_table, consumables[i], handling_policy,
          (i < car_sim_damage.size()) ? car_sim_damage[i] : drive::Vehicle::DamageMods{}, sim_damage_enabled, is_fh2,
          fh2_roads_ptr, (i < car_offroad_front_grip.size()) ? car_offroad_front_grip[i] : 1.0,
          (i < car_offroad_rear_grip.size()) ? car_offroad_rear_grip[i] : 1.0,
          (i < car_offroad_power.size()) ? car_offroad_power[i] : 1.0, (i == 0) ? &player_offroad_intensity : nullptr,
          (i == 0) ? &player_audio_surface : nullptr);
      vehicles[i]->step(in, *ground);
      drive::step_consumables(consumables[i], *vehicles[i], tuning, handling_policy, drive::Vehicle::kStep);
    }

    if (is_fh2 && !showroom_mode && fh2_h2h.active() && !vehicles.empty()) {
      fh2_h2h.step(drive::Vehicle::kStep, *ground, *vehicles[0]);
    }

    vfx_time += drive::Vehicle::kStep;
    update_field_fx(float(drive::Vehicle::kStep));

    // Record 20 Hz multi-car Rewind & Replay snapshots + sidecar world state.
    if (!showroom_mode) {
      const auto vcopy = snapshot_vehicles_vec();
      const RewindAuxSnapshot aux = build_fh2_rewind_aux(racing_line, director, fh2_skill_chain, fh2_h2h, showcase_dir);
      rewind_buf.record(vfx_time, vcopy, consumables, pit_ctrls, aux);
      rewind_sidecar.record(vfx_time, capture_rewind_sidecar_now());
      replay_dir.record_frame(vfx_time, vcopy);
    }

    // Live tyre skidmarks & smoke/exhaust VFX for player + up to 7 nearby AI cars (ARCH-22).
    const size_t vfx_car_count = std::min(total_cars, size_t(8));
    for (size_t i = 0; i < vfx_car_count; ++i) {
      const auto& veh = *vehicles[i];
      const drive::Vec3 cpos = veh.position();
      const drive::Quat crot = veh.orientation();
      const drive::Vec3 cvel = veh.velocity();
      const drive::Vec3 cfwd = drive::rotate(crot, drive::Vec3{0.0, 0.0, 1.0});
      const drive::Vec3 cright = drive::rotate(crot, drive::Vec3{1.0, 0.0, 0.0});
      const drive::Vec3 cup = drive::rotate(crot, drive::Vec3{0.0, 1.0, 0.0});

      world::VehicleVfxInput vfx_in{};
      vfx_in.vehicle_slot = uint32_t(i);
      vfx_in.car_pos = {float(cpos.x), float(cpos.y), float(cpos.z)};
      vfx_in.car_vel = {float(cvel.x), float(cvel.y), float(cvel.z)};
      vfx_in.car_forward = {float(cfwd.x), float(cfwd.y), float(cfwd.z)};
      vfx_in.car_right = {float(cright.x), float(cright.y), float(cright.z)};
      vfx_in.car_up = {float(cup.x), float(cup.y), float(cup.z)};
      const double cur_throttle = veh.applied_throttle();
      const int cur_gear = veh.gear();
      const double cur_rpm = veh.rpm();
      const double redline_rpm = std::max(1000.0, veh.params().redline_rpm);
      vfx_in.norm_rpm = float(cur_rpm / redline_rpm);
      vfx_in.throttle = float(cur_throttle);
      vfx_backfire_cd[i] = std::max(0.0f, vfx_backfire_cd[i] - float(drive::Vehicle::kStep));
      const bool high_rpm_upshift =
          (cur_gear > prev_vfx_gear[i] && prev_vfx_gear[i] >= 1 && cur_rpm > redline_rpm * 0.58);
      const bool high_rpm_downshift =
          (cur_gear >= 1 && cur_gear < prev_vfx_gear[i] && cur_rpm > redline_rpm * 0.58);
      const bool sharp_throttle_lift =
          (prev_vfx_throttle[i] > 0.65 && cur_throttle < 0.15 && cur_rpm > redline_rpm * 0.58);
      vfx_in.upshift_event = high_rpm_upshift;
      vfx_in.backfire_level = (i == 0) ? 2 : 1;
      if ((high_rpm_upshift || high_rpm_downshift || sharp_throttle_lift) && vfx_backfire_cd[i] <= 0.0f) {
        vfx_in.audio_backfire_pulses = 1u;
        vfx_in.backfire_level = 3;
        vfx_backfire_cd[i] = 0.22f;
      }
      prev_vfx_throttle[i] = cur_throttle;
      prev_vfx_gear[i] = cur_gear;

      if (i == 0 && !showroom_mode && veh.body_contact_force() > 1800.0) {
        const auto& bc = veh.strongest_body_contact();
        if (bc.force > 0.0 && std::isfinite(bc.point.x) && std::isfinite(bc.point.y) && std::isfinite(bc.point.z)) {
          vfx_in.scrape_pos = {float(bc.point.x), float(bc.point.y), float(bc.point.z)};
          vfx_in.scrape_normal = {float(bc.normal.x), float(bc.normal.y), float(bc.normal.z)};
        } else {
          vfx_in.scrape_pos = {float(cpos.x + cfwd.x * 1.9), float(cpos.y + 0.55), float(cpos.z + cfwd.z * 1.9)};
          vfx_in.scrape_normal = {float(-cfwd.x), 0.35f, float(-cfwd.z)};
        }
        vfx_in.scraping = true;
        vfx_in.scrape_should_spark = true;
      }

      const drive::Vec3 tip_l = cpos + drive::rotate(crot, drive::Vec3{-0.45, 0.32, -2.15});
      const drive::Vec3 tip_r = cpos + drive::rotate(crot, drive::Vec3{0.45, 0.32, -2.15});
      vfx_in.exhaust_tips[0] = {float(tip_l.x), float(tip_l.y), float(tip_l.z)};
      vfx_in.exhaust_tips[1] = {float(tip_r.x), float(tip_r.y), float(tip_r.z)};
      vfx_in.exhaust_tip_count = 2;

      const auto& wheels = veh.wheels();
      const auto& radii = veh.params().tyre_radius;
      const std::array<float, 3> surf_n =
          (cup.y >= 0.45) ? std::array<float, 3>{float(cup.x), float(cup.y), float(cup.z)}
                          : std::array<float, 3>{0.0f, 1.0f, 0.0f};
      const float veh_speed_mps = float(std::fabs(veh.speed()));
      for (size_t wi = 0; wi < 4; ++wi) {
        const auto& w = wheels[wi];
        const double wrad = radii[wi];
        const drive::Vec3 wcontact =
            cpos + drive::rotate(crot, drive::Vec3{w.centre.x, w.centre.y - wrad, w.centre.z});
        const double cs = std::cos(w.steer);
        const double sn = std::sin(w.steer);
        const drive::Vec3 wfwd = drive::rotate(crot, drive::Vec3{sn, 0.0, cs});
        const drive::Vec3 wright = drive::rotate(crot, drive::Vec3{cs, 0.0, -sn});

        world::WheelVfxInput wv{};
        wv.grounded = w.contact;
        wv.contact_pos = {float(wcontact.x), float(wcontact.y), float(wcontact.z)};
        wv.surface_normal = surf_n;
        wv.wheel_right = {float(wright.x), float(wright.y), float(wright.z)};
        wv.wheel_forward = {float(wfwd.x), float(wfwd.y), float(wfwd.z)};
        wv.tyre_width_m = (wi < 2) ? 0.24f : 0.28f;
        wv.slip_combined = float(std::hypot(w.slip_ratio, w.slip_angle));
        wv.wheel_speed_mps = float(std::fabs(w.omega * wrad));
        const uint8_t wsurf_id = (w.surface > 0) ? static_cast<uint8_t>(w.surface) : 0u;
        const drive::SurfacePhysicsEntry wsurf = surface_table.classify_from_ground_material(wsurf_id, is_fh2);
        const float wheel_dust_w =
            (i == 0) ? std::max(wsurf.dust_weight, player_offroad_intensity) : wsurf.dust_weight;
        wv.surface_index = w.surface;
        wv.surface.skid_r = (wheel_dust_w > 0.35f) ? 86u : 22u;
        wv.surface.skid_g = (wheel_dust_w > 0.35f) ? 72u : 22u;
        wv.surface.skid_b = (wheel_dust_w > 0.35f) ? 54u : 24u;
        wv.surface.skid_a = uint8_t(0.85f * 255.0f);
        wv.surface.skid_texture_index = (wheel_dust_w > 0.35f) ? 1 : 0;
        wv.surface.skid_min_intensity = 0.30f;
        wv.surface.smoke_weight = (wheel_dust_w > 0.35f) ? 0.0f : wsurf.smoke_weight;
        wv.surface.dust_weight = wheel_dust_w;

        vfx_in.wheels[wi] = wv;
        skid_sys.update_vehicle_wheel(i, wi, wv, float(vfx_time));

        // Emit warm Mediterranean off-road dust/dirt roost plumes from rear tyres (FH2-07).
        if (i == 0 && wi >= 2u && w.contact && player_offroad_intensity > 0.25f && veh_speed_mps > 4.0f) {
          const float side_sign = (wi == 2u) ? -1.0f : 1.0f;
          const std::array<float, 3> roost_pos{
              wv.contact_pos[0] - float(cfwd.x) * 0.24f,
              wv.contact_pos[1] + 0.14f,
              wv.contact_pos[2] - float(cfwd.z) * 0.24f,
          };
          const std::array<float, 3> roost_dir{
              -float(cfwd.x) * 0.72f + float(cup.x) * 0.65f + float(cright.x) * (0.20f * side_sign),
              -float(cfwd.y) * 0.72f + float(cup.y) * 0.65f + float(cright.y) * (0.20f * side_sign),
              -float(cfwd.z) * 0.72f + float(cup.z) * 0.65f + float(cright.z) * (0.20f * side_sign),
          };
          const float spd_scale = std::clamp((veh_speed_mps - 4.0f) / 26.0f, 0.25f, 1.45f);
          const float slip_boost = 1.0f + std::clamp(wv.slip_combined * 0.45f, 0.0f, 0.85f);
          const float roost_intensity = std::clamp(player_offroad_intensity * spd_scale * slip_boost, 0.20f, 1.85f);
          const uint64_t emitter_key = 0x4648324455535400ULL | uint64_t(wi);
          particle_sys.emit_continuous("fh2_offroad_dust", roost_pos, roost_dir, vfx_in.car_vel,
                                       float(drive::Vehicle::kStep), roost_intensity, emitter_key, wv.contact_pos[1]);
        }
      }
      particle_sys.update_vehicle(vfx_in, float(drive::Vehicle::kStep));
    }

    // Wall / barrier / terrain collision sparks even in solo free-roam / time-trial (total_cars == 1).
    player_wall_spark_cd = std::max(0.0f, player_wall_spark_cd - float(drive::Vehicle::kStep));
    if (!showroom_mode && !vehicles.empty() && vehicles[0]->body_contact_force() > 1800.0 &&
        player_wall_spark_cd <= 0.0f) {
      const auto& bc = vehicles[0]->strongest_body_contact();
      const drive::Vec3 cpos = vehicles[0]->position();
      const drive::Quat crot = vehicles[0]->orientation();
      const drive::Vec3 cvel = vehicles[0]->velocity();
      const drive::Vec3 cfwd = drive::rotate(crot, drive::Vec3{0.0, 0.0, 1.0});
      std::array<float, 3> hit_pos{};
      std::array<float, 3> hit_nrm{};
      if (bc.force > 0.0 && std::isfinite(bc.point.x) && std::isfinite(bc.point.y) && std::isfinite(bc.point.z)) {
        hit_pos = {float(bc.point.x), float(bc.point.y), float(bc.point.z)};
        hit_nrm = {float(bc.normal.x), float(bc.normal.y), float(bc.normal.z)};
      } else {
        hit_pos = {float(cpos.x + cfwd.x * 1.9), float(cpos.y + 0.55), float(cpos.z + cfwd.z * 1.9)};
        hit_nrm = {float(-cfwd.x), 0.35f, float(-cfwd.z)};
      }
      const float spd_mps = std::max(6.0f, float(std::hypot(cvel.x, cvel.z)));
      particle_sys.spawn_collision_impact(hit_pos, hit_nrm, {float(cvel.x), float(cvel.y), float(cvel.z)}, spd_mps,
                                          /*should_spark=*/true);
      player_wall_spark_cd = 0.08f;
    }

    // Step real SmashableWorld (player + AI vehicles) and emit SmashableEffects.xml bursts.
    if (smash_world_loaded && !showroom_mode && !vehicles.empty()) {
      smash_events.clear();
      const float step_dt_f = float(drive::Vehicle::kStep);
      smash_world.step(*vehicles[0], *ground, step_dt_f, smash_events);
      for (size_t i = 1; i < total_cars; ++i) {
        const auto& aiv = *vehicles[i];
        const drive::Vec3 ap = aiv.position();
        const drive::Vec3 av = aiv.velocity();
        const drive::Quat aq = aiv.orientation();
        const drive::Vec3 af = drive::rotate(aq, drive::Vec3{0.0, 0.0, 1.0});
        const drive::Vec3 ar = drive::rotate(aq, drive::Vec3{1.0, 0.0, 0.0});
        const drive::Vec3 au = drive::rotate(aq, drive::Vec3{0.0, 1.0, 0.0});
        world::SmashVehicleProxy proxy{};
        proxy.pos = {float(ap.x), float(ap.y), float(ap.z)};
        proxy.vel = {float(av.x), float(av.y), float(av.z)};
        proxy.fwd = {float(af.x), float(af.y), float(af.z)};
        proxy.right = {float(ar.x), float(ar.y), float(ar.z)};
        proxy.up = {float(au.x), float(au.y), float(au.z)};
        proxy.half_w = float(aiv.params().size.x * 0.5);
        proxy.half_h = float(aiv.params().size.y * 0.5);
        proxy.half_l = float(aiv.params().size.z * 0.5);
        proxy.mass_kg = float(aiv.params().mass);
        proxy.is_player = false;
        smash_world.collide_ai_vehicle(proxy, step_dt_f, smash_events);
      }
      for (const auto& ev : smash_events) {
        const std::array<float, 3>& fx_pos =
            (ev.impact_pos[0] != 0.0f || ev.impact_pos[1] != 0.0f || ev.impact_pos[2] != 0.0f) ? ev.impact_pos
                                                                                                : ev.pos;
        particle_sys.spawn_smashable_burst(ev.prop_stem, fx_pos, ev.impulse_vel, ev.surface_type_index,
                                           std::max(ev.closing_speed_mps, 6.0f));
      }
    }

    std::vector<drive::CarContactEvent> car_contacts;
    resolve_obb_multi_car_contacts(vehicles, total_cars, car_half_extents, car_sim_damage,
                                   (is_fh2 && fh2_h2h.active()) ? fh2_h2h.rival_vehicle() : nullptr,
                                   fh2_h2h_rival_extents, &fh2_h2h_rival_sim_damage, sim_damage_enabled, particle_sys,
                                   car_contacts);
    if (racing_line) {
      director.step(const_ptrs, drive::Vehicle::kStep);
      if (!showroom_mode && !vehicles.empty() && director.needs_checkpoint_reset(0u)) {
        const race::GridSlotPose rp = director.reset_pose_for_missed_checkpoint(0u);
        double gy = rp.y;
        (void)backend->collision().sample_height(rp.x, rp.z, gy);
        vehicles[0]->reset(drive::Vec3{rp.x, gy + 0.18, rp.z}, rp.heading_rad);
        vehicles[0]->settle_on_ground(*ground);
        director.clear_missed_checkpoint(0u);
      }
    }
    double step_skill_delta = 0.0;
    double step_drift_delta = 0.0;
    int step_near_miss_delta = 0;
    const bool step_offroad = (player_offroad_intensity > 0.25f);
    const bool skill_song_active = fh2_session ? fh2_session->hud_summary().skill_song_active : false;
    SkillChainBankEvent pending_skill_bank{};

    if (is_fh2 && !showroom_mode && !vehicles.empty()) {
      pending_skill_bank = step_fh2_road_and_skills(
          vehicles, total_cars, fh2_road_ai, fh2_h2h, fh2_skill_chain, fh2_roads_ptr, backend->collision(), vfx_time,
          smash_world_loaded, smash_events, car_contacts, fh2_session.get(), skill_song_active, particle_sys);
      step_skill_delta = fh2_skill_chain.step_skill_delta;
      step_drift_delta = fh2_skill_chain.step_drift_delta;
      step_near_miss_delta = fh2_skill_chain.step_near_miss_delta;
    }

    if (fh2_session) {
      fh2_session->step(drive::Vehicle::kStep, *vehicles[0], step_skill_delta, step_drift_delta, step_near_miss_delta,
                        step_offroad, skill_song_active);
      const drive::Vec3 p_now = vehicles[0]->position();
      if (showcase_dir.active()) {
        showcase_dir.step(drive::Vehicle::kStep, {float(p_now.x), float(p_now.y), float(p_now.z)});
      }
      if (showcase_dir.finished() && !showcase_dir.completion_claimed()) {
        int64_t sc_cr = 0;
        int sc_xp = 0;
        if (showcase_dir.claim_completion(sc_cr, sc_xp)) {
          const auto* sev = showcase_dir.active_event();
          if (sev) {
            fh2_completed_showcases.insert(sev->id);
            if (sev->event_id > 0) fh2_completed_showcases.insert(sev->event_id);
          }
          if (sc_cr > 0) fh2_session->progression().add_credits(sc_cr, true);
          if (sc_xp > 0) (void)fh2_session->progression().add_xp(sc_xp, true);
          board_toast_timer = 5.2f;
          const std::string sc_title = sev ? upper_ascii(sev->title) : std::string("HORIZON SHOWCASE");
          if (showcase_dir.player_won()) {
            board_toast_title = "SHOWCASE VICTORY!  //  " + sc_title;
          } else {
            board_toast_title = "SHOWCASE COMPLETE  //  " + sc_title;
          }
          board_toast_detail = "+" + format_comma_int(int(sc_cr)) + " CR  //  +" + format_comma_int(sc_xp) + " XP";

          PostRaceSummary sc_sum{};
          sc_sum.event_title = sev ? sev->title : std::string("Horizon Showcase");
          sc_sum.finish_position = showcase_dir.player_won() ? 1u : 2u;
          sc_sum.total_racers = 2u;
          sc_sum.best_lap_s = showcase_dir.elapsed_sec();
          sc_sum.clean_lap = true;
          sc_sum.base_cr = uint64_t(std::max<int64_t>(0, sc_cr));
          sc_sum.assist_bonus_cr = 0u;
          sc_sum.clean_bonus_cr = 0u;
          sc_sum.xp_earned = uint32_t(std::max(0, sc_xp));
          sc_sum.driver_level = uint32_t(std::max(1, fh2_session->progression().driver_level()));
          sc_sum.standings_rows = {
              showcase_dir.player_won() ? ("1. PLAYER (" + active_car_label + ")")
                                        : ("1. " + (sev ? sev->rival_vehicle : std::string("SHOWCASE RIVAL"))),
              showcase_dir.player_won() ? ("2. " + (sev ? sev->rival_vehicle : std::string("SHOWCASE RIVAL")))
                                        : ("2. PLAYER (" + active_car_label + ")"),
          };
          game_shell.set_post_race(sc_sum);
          populate_fh2_shell_career_events();
          sync_fh2_shell_and_map_state();
          if (!cfg.no_save) (void)fh2_session->save(nullptr);
          std::printf("[FH2] showcase finished: %s (won=%d, +%lld CR, +%d XP)\n",
                      sev ? sev->title.c_str() : "showcase", showcase_dir.player_won() ? 1 : 0,
                      static_cast<long long>(sc_cr), sc_xp);
        }
      }
      if (backend->update_streaming(p_now.x, p_now.z, 450.0) &&
          backend->visual_generation() != uploaded_world_gen) {
        uploaded_world_gen = backend->visual_generation();
        ground = backend->collision().ground() ? backend->collision().ground() : &fallback_ground;
        if (anim_world_loaded) {
          anim_world.invalidate_spectator_ground_cache();
          anim_world.invalidate_grass_ground_cache();
        }
        size_t new_tris = 0, new_tex = 0;
        std::string st_err;
        if (gpu_host.upload_world(*backend, mat_profile, has_mlp ? &mlp : nullptr, vfs, new_tris, new_tex, st_err)) {
          std::printf("[%s] stream-world: gen=%llu chunks=%zu tris=%zu textures=%zu at (%.0f, %.0f)\n",
                      badge.c_str(), static_cast<unsigned long long>(uploaded_world_gen), gpu_host.world_chunk_count(),
                      new_tris, new_tex, p_now.x, p_now.z);
        }
      }

      // Live Speed Trap & Speed Zone HUD banners driven directly from Fh2OpenWorldSession::last_speed_events()
      // (re-runnable for Personal Bests + Speed Zone completion/cancel events).
      if (!fh2_session->last_speed_events().empty()) {
        fh2_skill_chain.set_perk_max_mult_bonus(fh2_session->progression().perks().skill_chain_multiplier_bonus());
        bool speed_changed = false;
        for (const auto& sev : fh2_session->last_speed_events()) {
          if (sev.kind == freeroam::SpeedActivityEvent::kTrapTriggered) {
            const double kmh = sev.speed_mph * 1.609344;
            speed_trap_flash_timer = 0.45f;
            speed_trap_banner_timer = 4.0f;
            speed_trap_banner_kmh = kmh;
            speed_trap_banner_pb = sev.is_new_pb;
            speed_trap_banner_is_zone = false;
            speed_trap_banner_name = sev.label.empty() ? "SPEED TRAP" : sev.label;
            for (auto& trap : fh2_speed_traps) {
              if (trap.id == sev.id) {
                trap.triggered = true;
                trap.best_kmh = std::max(trap.best_kmh, kmh);
                particle_sys.trigger_speed_camera_flash(trap.gantry_pos);
                break;
              }
            }
            fh2_skill_chain.award_skill("SPEED TRAP", 1500, 0.50);
            speed_changed = true;
            std::printf("[FH2] speed-trap triggered: %s @ %.1f km/h%s\n", speed_trap_banner_name.c_str(), kmh,
                        sev.is_new_pb ? " (NEW PERSONAL BEST)" : "");
          } else if (sev.kind == freeroam::SpeedActivityEvent::kZoneCompleted) {
            const double kmh = sev.speed_mph * 1.609344;
            speed_trap_flash_timer = 0.45f;
            speed_trap_banner_timer = 4.5f;
            speed_trap_banner_kmh = kmh;
            speed_trap_banner_pb = sev.is_new_pb;
            speed_trap_banner_is_zone = true;
            speed_trap_banner_name = sev.label.empty() ? "SPEED ZONE" : sev.label;
            fh2_skill_chain.award_skill("SPEED ZONE", 2000, 0.60);
            speed_changed = true;
            std::printf("[FH2] speed-zone completed: %s @ %.1f km/h avg%s\n", speed_trap_banner_name.c_str(), kmh,
                        sev.is_new_pb ? " (NEW PERSONAL BEST)" : "");
          } else if (sev.kind == freeroam::SpeedActivityEvent::kZoneCancelled) {
            board_toast_timer = 3.0f;
            board_toast_title = "SPEED ZONE FAILED";
            board_toast_detail = sev.failed_off_road ? "OFF-ROAD FOR TOO LONG" : "LEFT SPEED ZONE CORRIDOR";
          }
        }
        if (speed_changed) {
          sync_fh2_shell_and_map_state();
          if (!cfg.no_save) (void)fh2_session->save(nullptr);
        }
      }

      // Live 315 Roads Discovered toast driven from Fh2OpenWorldSession::last_road_events().
      if (!fh2_session->last_road_events().empty()) {
        const auto hs = fh2_session->hud_summary();
        const auto& last_rev = fh2_session->last_road_events().back();
        board_toast_timer = 3.6f;
        board_toast_title = "ROAD DISCOVERED  (" + std::to_string(hs.roads_discovered) + " / " +
                            std::to_string(hs.roads_total) + ")";
        board_toast_detail =
            last_rev.road_name.empty() ? std::string("SOUTHERN EUROPE ROAD NETWORK") : upper_ascii(last_rev.road_name);
        std::printf("[FH2] road-discovered: %d/%d (%s)\n", hs.roads_discovered, hs.roads_total,
                    board_toast_detail.c_str());
      }

      // Live Car Challenges completion toast.
      {
        const size_t now_cc_done = fh2_session->car_challenges().total_completed();
        if (now_cc_done > prev_car_challenges_completed) {
          const size_t gained = now_cc_done - prev_car_challenges_completed;
          prev_car_challenges_completed = now_cc_done;
          board_toast_timer = 4.2f;
          board_toast_title = "CAR CHALLENGE COMPLETE!  +" + format_comma_int(int(gained * 1500u)) + " XP";
          board_toast_detail = upper_ascii(active_car_label) + "  //  " + std::to_string(now_cc_done) + " COMPLETED";
          sync_fh2_shell_and_map_state();
          if (!cfg.no_save) (void)fh2_session->save(nullptr);
        }
      }

      const auto& now_smashed = fh2_session->collectibles().board_smashed_flags();
      const auto& boards = fh2_session->collectibles().boards();
      if (prev_board_smashed.size() != now_smashed.size()) {
        prev_board_smashed = now_smashed;
      } else {
        const drive::Vec3 pvel = vehicles[0]->velocity();
        const std::array<float, 3> pvel_f{float(pvel.x), float(pvel.y), float(pvel.z)};
        for (size_t bi = 0; bi < now_smashed.size() && bi < boards.size(); ++bi) {
          if (now_smashed[bi] != 0 && prev_board_smashed[bi] == 0) {
            double gy = boards[bi].position[1];
            double hit_y = 0.0;
            if (backend->collision().sample_height(boards[bi].position[0], boards[bi].position[2], hit_y)) {
              gy = hit_y;
            }
            const std::array<float, 3> bpos{float(boards[bi].position[0]), float(gy + 0.9),
                                            float(boards[bi].position[2])};
            spawn_board_splinter_burst(bpos, pvel_f, float(gy));
            particle_sys.spawn_burst("sparkscollision", bpos, {0.0f, 1.0f, 0.0f}, pvel_f, 18, 1.25f, float(gy));
            particle_sys.spawn_burst("dust1", bpos, {0.0f, 1.0f, 0.0f}, pvel_f, 14, 1.10f, float(gy));
            prev_board_smashed[bi] = now_smashed[bi];

            board_toast_timer = 4.0f;
            if (boards[bi].kind == shift::games::fh2::Fh2BonusBoardKind::kFastTravel) {
              board_toast_title = "FAST TRAVEL DISCOUNT  -  BONUS BOARD SMASHED";
            } else {
              const int xp_val = (boards[bi].xp_value > 0) ? boards[bi].xp_value : 1000;
              board_toast_title = "+" + format_comma_int(xp_val) + " XP  -  BONUS BOARD SMASHED";
            }
            char bdet[96];
            std::snprintf(bdet, sizeof(bdet), "BOARDS SMASHED: %d / %d",
                          fh2_session->collectibles().boards_smashed(), fh2_session->collectibles().total_boards());
            board_toast_detail = bdet;

            fh2_skill_chain.set_perk_max_mult_bonus(fh2_session->progression().perks().skill_chain_multiplier_bonus());
            fh2_skill_chain.award_skill("BONUS BOARD", 1000, 0.50);
            sync_fh2_shell_and_map_state();
          }
        }
      }

      // Live Barn Find authentic 2-step proximity loop (FH2-27):
      // 1) First arrival within 180 m -> trigger Rumour ("BARN FIND RUMOUR IN AREA") without skipping straight to Found.
      // 2) Only once Rumour is active and player drives right up to real GameObjs.xml barn (< 30 m) -> Discover & Restore!
      {
        const auto& bdefs = fh2_session->collectibles().barn_defs();
        const auto& bstates = fh2_session->collectibles().barn_states();
        if (prev_barn_states.size() != bstates.size()) {
          prev_barn_states.clear();
          for (const auto& bs : bstates) prev_barn_states.push_back(bs.state);
        }
        bool barns_changed = false;
        for (size_t bi = 0; bi < bdefs.size() && bi < bstates.size(); ++bi) {
          const auto& bdef = bdefs[bi];
          auto cur_st = bstates[bi].state;
          const double bdist = std::hypot(p_now.x - bdef.position[0], p_now.z - bdef.position[2]);
          const double rdist = std::hypot(p_now.x - bdef.rumour_center[0], p_now.z - bdef.rumour_center[2]);
          if (cur_st == shift::games::fh2::Fh2BarnState::kNotSpawned ||
              cur_st == shift::games::fh2::Fh2BarnState::kPending) {
            if (std::min(bdist, rdist) < 180.0) {
              (void)fh2_session->collectibles().trigger_barn_rumour(bdef.id);
              cur_st = fh2_session->collectibles().barn_state(bdef.id);
            }
          } else if (cur_st == shift::games::fh2::Fh2BarnState::kRumour) {
            if (bdist < 30.0) {
              if (fh2_session->collectibles().discover_barn(bdef.id)) {
                (void)fh2_session->collectibles().begin_barn_restoration(bdef.id);
              }
              cur_st = fh2_session->collectibles().barn_state(bdef.id);
            }
          }
          if (bi < prev_barn_states.size() && cur_st != prev_barn_states[bi]) {
            const auto old_st = prev_barn_states[bi];
            prev_barn_states[bi] = cur_st;
            std::string car_lbl = resolve_car_label(bdef.car_media);
            if (car_lbl.empty()) car_lbl = bdef.car_name;
            if (static_cast<int>(old_st) < static_cast<int>(shift::games::fh2::Fh2BarnState::kRumour) &&
                cur_st == shift::games::fh2::Fh2BarnState::kRumour) {
              board_toast_timer = 4.5f;
              board_toast_title = "BARN FIND RUMOUR IN AREA";
              board_toast_detail = "SEARCH NEARBY BARNS TO DISCOVER A HIDDEN CLASSIC";
              barns_changed = true;
              std::printf("[FH2] barn-find rumour triggered: #%d\n", bdef.id);
            } else if (static_cast<int>(old_st) < static_cast<int>(shift::games::fh2::Fh2BarnState::kFound) &&
                       static_cast<int>(cur_st) >= static_cast<int>(shift::games::fh2::Fh2BarnState::kFound)) {
              board_toast_timer = 4.5f;
              board_toast_title = "BARN FIND DISCOVERED!";
              board_toast_detail = car_lbl + "  -  SENT TO HORIZON GARAGE FOR RESTORATION";
              barns_changed = true;
              std::printf("[FH2] barn-find discovered: #%d %s\n", bdef.id, car_lbl.c_str());
            } else if (old_st != shift::games::fh2::Fh2BarnState::kReady &&
                       cur_st == shift::games::fh2::Fh2BarnState::kReady) {
              board_toast_timer = 4.5f;
              board_toast_title = "BARN FIND RESTORED!";
              board_toast_detail = car_lbl + "  -  READY TO CLAIM IN GARAGE";
              barns_changed = true;
            }
          }
        }
        if (barns_changed) {
          populate_fh2_shell_barn_finds();
          sync_fh2_shell_and_map_state();
          if (!cfg.no_save) (void)fh2_session->save(nullptr);
        }
      }

      // Live FH2 Opening Sequence arrival check (FH2-21).
      if (fh2_intro_active && !fh2_session->opening().is_completed()) {
        if (fh2_intro_has_last_pos) {
          fh2_intro_driven_m += std::hypot(p_now.x - fh2_intro_last_pos.x, p_now.z - fh2_intro_last_pos.z);
        }
        fh2_intro_last_pos = p_now;
        fh2_intro_has_last_pos = true;
        bool arrived_festival = (fh2_intro_driven_m >= 280.0);
        if (!fh2_session->catalog().hubs.empty()) {
          const auto& nice_hub = fh2_session->catalog().hubs.front();
          if (std::hypot(p_now.x - nice_hub.position[0], p_now.z - nice_hub.position[2]) <= 65.0) {
            arrived_festival = true;
          }
        }
        if (arrived_festival && !fh2_intro_picker_opened && !cfg.headless && !game_shell.is_open()) {
          fh2_intro_picker_opened = true;
          populate_fh2_shell_starter_options();
          game_shell.open_starter_car_picker();
          std::printf("[FH2] intro-sequence: arrived at Nice Festival -> opening Starter Car picker\n");
        }
      }

      // Live FH2 4-Stage Championship progression & real points payout (20/16/14/12/10/8/6/4).
      if (fh2_session->championship().is_active() && !fh2_champ_stage_awarded && !fh2_champ_next_stage_ready &&
          racing_line) {
        const auto* rp0 = director.racer(0);
        bool stage_finished = (rp0 != nullptr && rp0->finished);
        if (!stage_finished && !racing_line->is_closed_circuit() && !racing_line->ai_line().points.empty()) {
          const auto& fin_pt = racing_line->ai_line().points.back();
          if (std::hypot(p_now.x - double(fin_pt.x), p_now.z - double(fin_pt.z)) <= 35.0) {
            stage_finished = true;
          }
        }
        if (stage_finished) {
          const int place = std::clamp(int(rp0 ? rp0->position : 1u), 1, 8);
          std::vector<int> ai_places;
          for (size_t ri = 1; ri < total_cars; ++ri) {
            if (const auto* rpi = director.racer(ri)) {
              ai_places.push_back(std::clamp(int(rpi->position), 1, 8));
            }
          }
          const int total_stages = std::max(1, int(fh2_session->championship().total_stages()));
          const auto payout = fh2_session->complete_championship_stage(place, ai_places);
          const bool has_next_stage = fh2_session->advance_championship_stage();
          char ctitle[160];
          char cdet[160];
          if (has_next_stage && !fh2_session->championship().is_championship_complete()) {
            fh2_champ_stage_awarded = false;
            fh2_champ_next_stage_ready = true;
            fh2_champ_last_completed_stage = payout.stage_index + 1;
            std::snprintf(ctitle, sizeof(ctitle), "STAGE %d/%d COMPLETE  //  NEXT STAGE READY",
                          fh2_champ_last_completed_stage, total_stages);
            std::snprintf(cdet, sizeof(cdet), "P%d (+%d PTS, +%s CR, +%s XP) - PRESS [X] OR [ENTER] FOR NEXT STAGE",
                          payout.place, payout.points_awarded, format_comma_int(int(payout.credits)).c_str(),
                          format_comma_int(payout.xp).c_str());
            board_toast_timer = 5.5f;
            board_toast_title = ctitle;
            board_toast_detail = cdet;
          } else {
            fh2_champ_stage_awarded = true;
            fh2_champ_next_stage_ready = false;
            const auto outcome = fh2_session->finalize_championship();
            if (outcome.finished) {
              if (outcome.trophy_awarded || outcome.won) {
                std::snprintf(ctitle, sizeof(ctitle), "CHAMPIONSHIP TROPHY WON!  //  P%d (%d PTS)",
                              outcome.final_position, outcome.player_points);
              } else {
                std::snprintf(ctitle, sizeof(ctitle), "CHAMPIONSHIP FINISHED P%d  (%d PTS)", outcome.final_position,
                              outcome.player_points);
              }
              std::snprintf(cdet, sizeof(cdet), "CHAMPIONSHIP BONUS +%s CR  //  +%s XP",
                            format_comma_int(int(outcome.bonus_credits)).c_str(),
                            format_comma_int(outcome.bonus_xp).c_str());
              board_toast_timer = 5.5f;
              board_toast_title = ctitle;
              board_toast_detail = cdet;
            }
          }
          populate_fh2_shell_career_events();
          sync_fh2_shell_and_map_state();
          if (!cfg.no_save) (void)fh2_session->save(nullptr);
          std::printf("[FH2] championship stage %d/%d completed: place=%d pts=+%d cr=+%lld xp=+%d next=%d\n",
                      payout.stage_index + 1, total_stages, payout.place, payout.points_awarded,
                      static_cast<long long>(payout.credits), payout.xp, fh2_champ_next_stage_ready ? 1 : 0);
        }
      }

      // Live FH2 Bucket List tracking & pass/fail toast (FH2-25).
      {
        const double bl_speed_kmh = std::fabs(vehicles[0]->speed()) * 3.6;
        if (fh2_session->bucket_list().is_active()) {
          fh2_bl_was_active = true;
          fh2_bl_active_id = fh2_session->bucket_list().active_id();
          fh2_bl_peak_kmh = std::max(fh2_bl_peak_kmh, bl_speed_kmh);
        } else if (fh2_bl_was_active) {
          fh2_bl_was_active = false;
          const auto bl_st = fh2_session->bucket_list().status();
          const auto* bdef = fh2_session->catalog().find_bucket_list(fh2_bl_active_id);
          if (bl_st == shift::games::fh2::Fh2BucketListStatus::kPassed) {
            board_toast_timer = 4.5f;
            board_toast_title = "BUCKET LIST COMPLETE!";
            if (bdef) {
              board_toast_detail = bdef->name + "  -  +" + format_comma_int(int(bdef->reward_credits)) + " CR  //  +" +
                                   format_comma_int(bdef->reward_xp) + " XP";
            } else {
              board_toast_detail = "CHALLENGE PASSED  -  CR & XP AWARDED";
            }
            populate_fh2_shell_career_events();
            sync_fh2_shell_and_map_state();
            if (!cfg.no_save) (void)fh2_session->save(nullptr);
          } else if (bl_st == shift::games::fh2::Fh2BucketListStatus::kFailed) {
            board_toast_timer = 4.0f;
            board_toast_title = "BUCKET LIST FAILED";
            board_toast_detail = "TIME EXPIRED  -  SELECT FROM HORIZON EVENTS TO RETRY";
          }
        }
      }

      // Live FH2 physical Head-to-Head duel completion & +5,000 CR / +1,500 XP payout (FH2-19).
      if (fh2_h2h.finished()) {
        const bool won = fh2_h2h.player_won();
        const std::string rival_nm = fh2_h2h.rival_name();
        const int64_t stake = fh2_h2h.stake_cr();
        fh2_h2h.reset();
        fh2_map_waypoint_active = false;
        fh2_session->navigation().clear_gps();
        if (won) {
          fh2_session->progression().add_credits(stake, true);
          (void)fh2_session->progression().add_xp(1500, true);
          (void)fh2_session->progression().record_sponsor_action("h2h", 1);
          sync_fh2_shell_and_map_state();
          if (!cfg.no_save) (void)fh2_session->save(nullptr);
          board_toast_timer = 4.5f;
          board_toast_title = "HEAD-TO-HEAD VICTORY!  +" + format_comma_int(int(stake)) + " CR  //  +1,500 XP";
          board_toast_detail = "DEFEATED " + rival_nm + " TO THE FINISH LINE";
          std::printf("[FH2] head-to-head WON vs %s (+%lld CR, +1500 XP)\n", rival_nm.c_str(),
                      static_cast<long long>(stake));
        } else {
          board_toast_timer = 4.0f;
          board_toast_title = "HEAD-TO-HEAD DEFEAT";
          board_toast_detail = rival_nm + " REACHED THE FINISH FIRST";
          std::printf("[FH2] head-to-head LOST vs %s\n", rival_nm.c_str());
        }
      }

      // Live FH2 Car Meet Showdown completion via Fh2CarMeetManager::complete_showdown().
      if (fh2_showdown.active) {
        fh2_showdown.elapsed_s += drive::Vehicle::kStep;
        const double sd_dist = std::hypot(p_now.x - fh2_showdown.finish_pos[0], p_now.z - fh2_showdown.finish_pos[2]);
        if (sd_dist <= 30.0) {
          fh2_showdown.active = false;
          fh2_map_waypoint_active = false;
          fh2_session->navigation().clear_gps();
          const auto sd_res = fh2_session->car_meets().complete_showdown(
              fh2_showdown.elapsed_s, fh2_session->progression().perks().credits_multiplier(),
              fh2_session->progression().perks().xp_multiplier(),
              fh2_session->progression().perks().car_meet_perk_active());
          if (sd_res.reward_credits > 0) fh2_session->progression().add_credits(sd_res.reward_credits, false);
          if (sd_res.reward_xp > 0) (void)fh2_session->progression().add_xp(sd_res.reward_xp, false);
          board_toast_timer = 4.5f;
          board_toast_title = sd_res.player_won ? "CAR MEET SHOWDOWN VICTORY!" : "CAR MEET SHOWDOWN FINISHED";
          char sdbuf[160];
          std::snprintf(sdbuf, sizeof(sdbuf), "TIME %.2FS VS %.2FS  //  +%s CR  //  +%s XP", sd_res.player_time_s,
                        sd_res.opponent_time_s, format_comma_int(int(sd_res.reward_credits)).c_str(),
                        format_comma_int(sd_res.reward_xp).c_str());
          board_toast_detail = sdbuf;
          sync_fh2_shell_and_map_state();
          if (!cfg.no_save) (void)fh2_session->save(nullptr);
          std::printf("[FH2] car-meet showdown finished: won=%d time=%.2fs (+%lld CR, +%d XP)\n",
                      sd_res.player_won ? 1 : 0, sd_res.player_time_s, static_cast<long long>(sd_res.reward_credits),
                      sd_res.reward_xp);
        }
      }

      // Live Fast & Furious standalone campaign event completion (FH2-36).
      if (fh2_fnf_active && !fh2_session->fnf_events().empty()) {
        const auto* rp0 = racing_line ? director.racer(0) : nullptr;
        bool fnf_done = (rp0 != nullptr && rp0->finished);
        if (!fnf_done && fh2_fnf_has_finish) {
          if (std::hypot(p_now.x - fh2_fnf_finish_pos[0], p_now.z - fh2_fnf_finish_pos[2]) <= 35.0) {
            fnf_done = true;
          }
        }
        if (fnf_done) {
          fh2_fnf_active = false;
          fh2_fnf_has_finish = false;
          fh2_map_waypoint_active = false;
          fh2_session->navigation().clear_gps();
          if (fh2_session->complete_fnf_event(fh2_fnf_event_idx)) {
            const size_t fi = size_t(std::clamp(fh2_fnf_event_idx, 0, int(fh2_session->fnf_events().size()) - 1));
            const auto& fev = fh2_session->fnf_events()[fi];
            board_toast_timer = 5.0f;
            board_toast_title = "FAST & FURIOUS EVENT COMPLETE!  +" + format_comma_int(int(fev.reward_cr)) + " CR";
            board_toast_detail = upper_ascii(fev.title) + "  -  HERO CAR AWARDED TO GARAGE";
            sync_fh2_garage_ownership_to_shell();
            populate_fh2_shell_career_events();
            sync_fh2_shell_and_map_state();
            if (!cfg.no_save) (void)fh2_session->save(nullptr);
            std::printf("[FH2] fnf event completed: #%d '%s' (+%lld CR)\n", fh2_fnf_event_idx + 1, fev.title.c_str(),
                        static_cast<long long>(fev.reward_cr));
          }
        }
      }
    } else if (fm3_session && mlp_provider) {
      (void)fm3_session->step(drive::Vehicle::kStep, mut_ptrs, consumables);
    }

    // Credit banked FH2 Skill Chain from Fh2SkillChainTracker, tick HUD timers, and advance splinter debris.
    if (is_fh2 && !showroom_mode && !vehicles.empty()) {
      const float step_dt_f = float(drive::Vehicle::kStep);
      if (pending_skill_bank.banked && pending_skill_bank.base_score > 0) {
        int xp_awarded = 0;
        int64_t banked_pts = pending_skill_bank.total_banked_score;
        int sp_earned = 0;
        if (fh2_session) {
          const auto bank_res = fh2_session->progression().bank_skill_chain(
              pending_skill_bank.base_score, pending_skill_bank.base_multiplier, pending_skill_bank.skill_song_active);
          (void)fh2_session->progression().record_sponsor_action("skills", 1);
          xp_awarded = bank_res.xp_awarded;
          banked_pts = bank_res.banked_points;
          sp_earned = bank_res.skill_points_earned;
          sync_fh2_shell_and_map_state();
          if (!cfg.no_save) (void)fh2_session->save(nullptr);
        } else {
          xp_awarded = std::max(50, int(banked_pts / 10));
        }
        fh2_skill_chain.banked_toast_timer = 2.5f;
        fh2_skill_chain.banked_toast_title = "SKILL CHAIN BANKED!  +" + format_comma_int(xp_awarded) + " XP";
        fh2_skill_chain.banked_toast_detail =
            format_comma_int(int(banked_pts)) + " SKILL PTS" +
            (sp_earned > 0 ? ("  -  +" + std::to_string(sp_earned) + " SKILL POINT") : "");
        std::printf("[FH2] skill-chain banked: %lld pts -> +%d XP (+%d SP)\n", static_cast<long long>(banked_pts),
                    xp_awarded, sp_earned);
      }

      if (speed_trap_flash_timer > 0.0f) speed_trap_flash_timer = std::max(0.0f, speed_trap_flash_timer - step_dt_f);
      if (speed_trap_banner_timer > 0.0f) speed_trap_banner_timer = std::max(0.0f, speed_trap_banner_timer - step_dt_f);
      if (board_toast_timer > 0.0f) board_toast_timer = std::max(0.0f, board_toast_timer - step_dt_f);
      if (fast_travel_banner_timer > 0.0f) {
        fast_travel_banner_timer = std::max(0.0f, fast_travel_banner_timer - step_dt_f);
      }

      advance_board_debris(board_debris, step_dt_f);
    }

    if (!showroom_mode && !vehicles.empty()) {
      const drive::Vec3 p_emit = vehicles[0]->position();
      particle_sys.update_world_emitters({float(p_emit.x), float(p_emit.y), float(p_emit.z)},
                                         float(tod_clock.hour()), float(drive::Vehicle::kStep));
    }
    particle_sys.step(float(drive::Vehicle::kStep), {1.0f, 0.0f, 0.0f}, 1.5f);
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
    if (is_fh2 && fh2_h2h.active() && fh2_h2h.rival_vehicle()) {
      const auto* rv = fh2_h2h.rival_vehicle();
      const auto p = rv->position();
      const auto fwd = drive::rotate(rv->orientation(), drive::Vec3{0.0, 0.0, 1.0});
      MinimapCarMarker rm{};
      rm.world_x = p.x;
      rm.world_z = p.z;
      rm.heading_rad = std::atan2(fwd.x, fwd.z);
      rm.is_player = false;
      rm.color_rgba = ui::rgba(236, 48, 192, 255);
      markers.push_back(rm);
    }
    return markers;
  };

  VfsAudioHost audio_host;
  Fh2LiveAudioAdapter fh2_audio_bridge;
  auto load_engine_audio_for_car = [&](std::string_view media_name, double redline_rpm) -> bool {
    const double idle_r = vehicles.empty() ? 850.0 : vehicles[0]->params().idle_rpm;
    return load_vfs_car_engine_audio(fh2_audio_bridge, audio_host, catalog.get(), media_name, idle_r, redline_rpm,
                                     fh2_retail_mirror.active_car_upgrades);
  };
  const bool start_muted = !cfg.sound;
  if (audio_host.init(vfs, game_id, start_muted, cfg.headless, nullptr)) {
    const drive::Vehicle* pv0 = vehicles.empty() ? nullptr : vehicles[0].get();
    configure_vfs_audio_adapter(fh2_audio_bridge, audio_host, cfg.game_root_given, cfg.sound_dir, cfg.audio_tap_path,
                                game_id, badge, car_stats.media_name, fh2_retail_mirror.active_car_upgrades, pv0,
                                cfg.headless, start_muted);
    if (!fh2_audio_bridge.fh2_active())
      (void)load_engine_audio_for_car(car_stats.media_name, vehicles[0]->params().redline_rpm);
    std::printf("[%s] audio-live: dev=%d tracks=%zu muted=%d fh2_live=%d xma=%d now=%s\n", badge.c_str(),
                audio_host.device_active() ? 1 : 0, audio_host.discovered_track_count(), audio_host.muted() ? 1 : 0,
                fh2_audio_bridge.fh2_active() ? 1 : 0, audio_host.using_real_xma_engine() ? 1 : 0,
                audio_host.now_playing_label().c_str());
  }

  if (const int intro_rc = run_vfs_play_intro_cli(cfg, vfs, game_id, badge); intro_rc >= 0) {
    shutdown_vfs_audio_adapter(fh2_audio_bridge, audio_host, badge, cfg.audit_out_path);
    gpu_host.shutdown();
    return intro_rc;
  }
  Fh2BootFlowHost fh2_boot_flow;
  const bool fh2_has_existing_save =
      !cfg.no_save && (have_fh2_retail_mirror || (fh2_session && fh2_session->progression().driver_xp() > 0));
  fh2_boot_flow.init(cfg, vfs, is_fh2, fh2_has_existing_save, car_stats.media_name, ui4_host, &audio_host);
  set_active_fh2_boot_flow_host(is_fh2 ? &fh2_boot_flow : nullptr);
  double fh2_flow_stage_driven_m = 0.0;
  drive::Vec3 fh2_flow_last_pos = vehicles.empty() ? drive::Vec3{} : vehicles[0]->position();

  MultiGameCameraRig cam_rig;
  cam_rig.set_mode(parse_camera_mode_arg(cfg.view));
  cam_rig.reset_smoothing(*vehicles[0]);

  auto build_poses_with_fx = [&](bool is_cockpit) {
    if (field_fx.size() < total_cars) field_fx.resize(total_cars);
    std::vector<GpuCarPose> poses;
    poses.reserve(total_cars + 24u);
    const std::vector<ReplayCarPose> replay_cars = replay_dir.is_active() ? replay_dir.evaluate_cars()
                                                                          : std::vector<ReplayCarPose>{};
    const double cur_hour = has_tod ? tod_clock.hour() : cfg.hour;
    double wrapped_hour = std::fmod(cur_hour, 24.0);
    if (wrapped_hour < 0.0) wrapped_hour += 24.0;
    const bool has_switch_curve = has_tod && (tod_system.active_preset(tod_clock).curves.count("SwitchOnLights") > 0);
    const bool dusk_or_night =
        has_switch_curve ? (tod_state.switch_on_lights > 0.15f)
                         : (has_tod ? (tod_state.switch_on_lights > 0.15f || tod_state.is_moon ||
                                       tod_state.night_color_grade > 0.25f || wrapped_hour < 6.5 || wrapped_hour > 18.0)
                                    : (wrapped_hour < 6.5 || wrapped_hour > 18.0 ||
                                       (is_fm4 && (tod_preset == world::IblTodPreset::kDusk ||
                                                   tod_preset == world::IblTodPreset::kNight))));
    const bool night_lights = dusk_or_night || (has_tod && tod_state.night_color_grade > 0.25f) ||
                              (sky_sample.sun_direction[1] < 0.08f);

    for (size_t i = 0; i < total_cars; ++i) {
      auto p = make_gpu_car_pose(*vehicles[i], car_paints[i], car_asset_indices[i]);
      if (i < replay_cars.size()) {
        const auto& rc = replay_cars[i];
        p.position = {rc.pos[0], rc.pos[1], rc.pos[2]};
        p.orientation = drive::Quat{rc.ori_wxyz[1], rc.ori_wxyz[2], rc.ori_wxyz[3], rc.ori_wxyz[0]};
        for (size_t wi = 0; wi < 4; ++wi) {
          p.wheels[wi].steer_rad = (wi < 2) ? rc.steer_rad : 0.0f;
          p.wheels[wi].spin_rad = rc.wheel_spin_rad;
        }
        p.brake_lights_on = (rc.brake > 0.1f);
      } else {
        p.brake_lights_on = field_fx[i].brake_lights_on;
      }
      p.brake_glow_front = field_fx[i].brake_glow_front;
      p.brake_glow_rear = field_fx[i].brake_glow_rear;
      p.active_aero_deploy = field_fx[i].active_aero_deploy;
      p.headlights_on = dusk_or_night;
      p.reverse_lights_on = field_fx[i].reverse_lights_on;
      p.steer_wheel_rad = float(vehicles[i]->shaped_input().steer) * 2.2f;
      p.is_cockpit_view = (i == 0 && is_cockpit);
      if (i == 0 && autovista_active) {
        autovista.apply_to_car_pose(p);
      }
      poses.push_back(p);
    }

    if (is_fh2 && !showroom_mode && !vehicles.empty()) {
      const drive::Vec3 ppos = vehicles[0]->position();

      auto append_fh2_road_car = [&](const drive::Vec3& pos, const drive::Quat& ori, double steer_angle,
                                     double wheel_spin, bool braking, size_t asset_idx,
                                     const std::array<float, 3>& paint) {
        const double dx = pos.x - ppos.x;
        const double dz = pos.z - ppos.z;
        if (dx * dx + dz * dz > 360.0 * 360.0) return;

        GpuCarPose p{};
        p.position = pos;
        p.orientation = ori;
        p.asset_index = asset_idx;
        p.paint = paint;
        const float spin_f = float(wheel_spin);
        const float steer_f = float(steer_angle);
        for (size_t wi = 0; wi < 4; ++wi) {
          p.wheels[wi].local_centre = {float(base_params.wheel_centres[wi].x), float(base_params.wheel_centres[wi].y),
                                       float(base_params.wheel_centres[wi].z)};
          p.wheels[wi].steer_rad = (wi < 2) ? steer_f : 0.0f;
          p.wheels[wi].spin_rad = spin_f;
          p.wheels[wi].radius = float(base_params.tyre_radius[wi]);
          p.wheels[wi].right_side = (wi == 1 || wi == 3);
        }
        p.steer_wheel_rad = steer_f * 2.2f;
        p.headlights_on = night_lights;
        p.brake_lights_on = braking;
        p.reverse_lights_on = false;
        p.is_cockpit_view = false;
        poses.push_back(p);
      };

      // 14 active Anthem.nav multi-model AI traffic vehicles (5 distinct real .carbin road cars + distinct paints).
      for (const auto& t : fh2_road_ai.traffic()) {
        if (!t.active) continue;
        const size_t aidx = traffic_asset_indices.empty()
                                ? player_asset_idx
                                : traffic_asset_indices[t.asset_slot % traffic_asset_indices.size()];
        append_fh2_road_car(t.position, t.orientation, t.steer_angle, t.wheel_spin, t.braking, aidx, t.paint);
      }

      // 6 roaming Horizon Drivatars (5 distinct real .carbin sports/supercars + authentic OEM paints).
      for (const auto& dr : fh2_road_ai.drivatars()) {
        if (!dr.active) continue;
        size_t aidx = player_asset_idx;
        std::string_view drivatar_media;
        if (!drivatar_asset_indices.empty()) {
          const size_t slot = dr.asset_slot % drivatar_asset_indices.size();
          aidx = drivatar_asset_indices[slot];
          if (slot < drivatar_asset_media.size()) drivatar_media = drivatar_asset_media[slot];
        } else if (!traffic_asset_indices.empty()) {
          const size_t slot = dr.asset_slot % traffic_asset_indices.size();
          aidx = traffic_asset_indices[slot];
          if (slot < traffic_asset_media.size()) drivatar_media = traffic_asset_media[slot];
        }
        const std::array<float, 3> drivatar_paint =
            resolve_oem_paint_for_car(catalog.get(), drivatar_media, dr.paint);
        append_fh2_road_car(dr.position, dr.orientation, dr.steer_angle, dr.wheel_spin, dr.braking, aidx,
                            drivatar_paint);
      }

      // Physical Head-to-Head duel rival car (real drive::Vehicle using a loaded Drivatar .carbin model).
      if (fh2_h2h.active() && fh2_h2h.rival_vehicle()) {
        auto hp = make_gpu_car_pose(*fh2_h2h.rival_vehicle(), fh2_h2h_rival_paint, fh2_h2h_rival_asset_idx);
        hp.headlights_on = night_lights;
        hp.brake_lights_on = (fh2_h2h.rival_vehicle()->shaped_input().brake > 0.15);
        hp.steer_wheel_rad = float(fh2_h2h.rival_vehicle()->shaped_input().steer) * 2.2f;
        hp.is_cockpit_view = false;
        poses.push_back(hp);
      }

      // Parked Horizon Car Meet showcase cars (5 distinct OEM-painted cars in a roadside fan arc).
      if (fh2_car_meet_active && !fh2_car_meet_cars.empty()) {
        for (const auto& sc : fh2_car_meet_cars) {
          append_fh2_road_car(sc.position, sc.orientation, 0.0, 0.0, false, sc.asset_index, sc.paint);
        }
      }

      // Publish visible FH2 roadside Speed Trap gantries within 500 m of player.
      std::vector<SpeedTrapGpuPose> visible_traps;
      visible_traps.reserve(fh2_speed_traps.size());
      for (const auto& trap : fh2_speed_traps) {
        const double dx = double(trap.gantry_pos[0]) - ppos.x;
        const double dz = double(trap.gantry_pos[2]) - ppos.z;
        if (dx * dx + dz * dz > 500.0 * 500.0) continue;
        visible_traps.push_back(SpeedTrapGpuPose{trap.gantry_pos, trap.yaw_rad, trap.triggered});
      }
      gpu_host.set_speed_traps(visible_traps);

      // Update live regional PostProcessingZones grading + Mediterranean ocean plane every frame.
      sync_fh2_ocean_and_post_zone(/*log_startup=*/false);

      if (fh2_session) {
        // Publish ALL visible unsmashed real GameObjs.xml FH2 bonus boards within 300 m of player.
        std::vector<BonusBoardPose> visible_boards;
        const auto& boards = fh2_session->catalog().bonus_boards;
        const auto& smashed = fh2_session->collectibles().board_smashed_flags();
        for (size_t bi = 0; bi < boards.size(); ++bi) {
          if (bi < smashed.size() && smashed[bi] != 0) continue;
          const double bx = boards[bi].position[0];
          const double bz = boards[bi].position[2];
          const double dx = bx - ppos.x;
          const double dz = bz - ppos.z;
          if (dx * dx + dz * dz > 300.0 * 300.0) continue;
          double gy = boards[bi].position[1];
          double hit_y = 0.0;
          if (backend->collision().sample_height(bx, bz, hit_y)) gy = hit_y;
          const float yaw =
              (std::fabs(boards[bi].yaw_rad) > 1e-4) ? float(boards[bi].yaw_rad) : std::fmod(float(boards[bi].id) * 1.13f, 6.2831853f);
          visible_boards.push_back(BonusBoardPose{
              {float(bx), float(gy), float(bz)},
              yaw,
              boards[bi].kind == shift::games::fh2::Fh2BonusBoardKind::kFastTravel,
          });
        }
        gpu_host.set_bonus_boards(visible_boards);

        // Publish animated Horizon festival sail-banners & live Showcase rival prop (FH2-24).
        if (has_festival_anchor) {
          const auto banners = shift::games::fh2::build_festival_banners(
              festival_anchor, festival_anchor_heading, float(vfx_time), 8u);
          std::vector<FestivalBannerGpuPose> gpu_banners;
          gpu_banners.reserve(banners.size());
          for (const auto& bn : banners) {
            double bgy = bn.position[1];
            double hit_y = 0.0;
            if (backend->collision().sample_height(bn.position[0], bn.position[2], hit_y)) bgy = hit_y;
            gpu_banners.push_back(FestivalBannerGpuPose{
                {bn.position[0], float(bgy), bn.position[2]}, bn.yaw_rad, bn.sway_rad, bn.height_m, bn.style});
          }
          gpu_host.set_festival_banners(gpu_banners);
        }
        if (showcase_dir.active()) {
          const auto rpose = showcase_dir.rival_pose();
          const auto* sev = showcase_dir.active_event();
          const drive::Vec3 pfwd = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
          const float player_yaw = std::atan2(float(pfwd.x), float(pfwd.z));
          ShowcaseRivalGpuPose sr{};
          sr.active = true;
          const bool rpose_valid = std::isfinite(rpose.pos[0]) && std::isfinite(rpose.pos[1]) &&
                                   std::isfinite(rpose.pos[2]) &&
                                   (std::fabs(rpose.pos[0]) > 1e-3f || std::fabs(rpose.pos[2]) > 1e-3f);
          const double rdist_xz = rpose_valid
                                      ? std::hypot(double(rpose.pos[0]) - ppos.x, double(rpose.pos[2]) - ppos.z)
                                      : 1e9;
          if (rpose_valid && rdist_xz <= 450.0) {
            // Keep the showcase rival framed ahead of the player on launch while following its .fcx motion.
            const float dx_r = rpose.pos[0] - float(ppos.x);
            const float dz_r = rpose.pos[2] - float(ppos.z);
            const float fwd_proj = dx_r * float(pfwd.x) + dz_r * float(pfwd.z);
            const float lead_boost = (fwd_proj < 48.0f) ? (48.0f - fwd_proj) : 0.0f;
            sr.position = {rpose.pos[0] + float(pfwd.x) * lead_boost, rpose.pos[1],
                           rpose.pos[2] + float(pfwd.z) * lead_boost};
            if (sev && sev->slug == "train") {
              const float rx_right = float(pfwd.z);
              const float rz_right = -float(pfwd.x);
              sr.position[0] += rx_right * 16.0f;
              sr.position[2] += rz_right * 16.0f;
              double gy = double(sr.position[1]);
              if (backend->collision().sample_height(double(sr.position[0]), double(sr.position[2]), gy)) {
                sr.position[1] = float(gy);
              }
            } else {
              sr.position[1] = std::min(sr.position[1], float(ppos.y) + 16.0f);
            }
            sr.yaw_rad = std::isfinite(rpose.yaw_rad) ? rpose.yaw_rad : player_yaw;
            sr.pitch_rad = std::isfinite(rpose.pitch_rad) ? rpose.pitch_rad : 0.0f;
            sr.roll_rad = std::isfinite(rpose.roll_rad) ? rpose.roll_rad : 0.0f;
          } else {
            // Smooth forward escort fallback when the .fcx world position is off-hub.
            const float alt_off = (sev && sev->slug == "train") ? 0.0f : 10.8f;
            sr.position = {float(ppos.x) + float(pfwd.x) * 76.0f,
                           float(ppos.y) + alt_off + ((alt_off > 0.0f) ? (std::sin(float(vfx_time) * 0.9f) * 1.1f) : 0.0f),
                           float(ppos.z) + float(pfwd.z) * 76.0f};
            sr.yaw_rad = player_yaw + 0.12f;
            sr.pitch_rad = -0.05f + rpose.pitch_rad * 0.20f;
            sr.roll_rad = (alt_off > 0.0f) ? (0.18f * std::sin(float(vfx_time) * 0.8f)) : 0.0f;
          }
          sr.scale = (sev && sev->rival_scale > 0.1f) ? std::clamp(sev->rival_scale * 0.45f, 1.0f, 3.0f) : 1.15f;
          gpu_host.set_showcase_rival(sr);
        } else {
          if (gpu_host.has_showcase_pgeo_model()) {
            gpu_host.clear_showcase_pgeo_model();
          }
          gpu_host.set_showcase_rival(ShowcaseRivalGpuPose{});
        }
      }
    } else {
      gpu_host.set_speed_traps({});
      gpu_host.set_regional_grading(RegionalGradingParams{});
      gpu_host.set_ocean_plane(false, -100.0f);
    }

    return poses;
  };

  auto sync_post_and_lut = [&](const float vp[16], const CameraProjParams& cam_proj, bool is_cockpit, float dt_sec,
                               float elapsed_sec) {
    if (!renderer.post()) return;
    int zone_idx = -1;
    if (has_tod && !vehicles.empty()) {
      const drive::Vec3 vpos = vehicles[0]->position();
      zone_idx = tod_system.zones.find_zone(float(vpos.x), float(vpos.z));
      const bool reset_zones = !zone_blender.initialized || cfg.headless;
      if (reset_zones) {
        zone_blender.update(tod_system.zones, tod_system.post_config, float(vpos.x), float(vpos.z), 0.0f, true);
      } else if (dt_sec > 0.0f) {
        zone_blender.update(tod_system.zones, tod_system.post_config, float(vpos.x), float(vpos.z), dt_sec, false);
      }
    }

    const bool active_lut = has_tod ? has_fh2_lut : has_track_lut;
    const bool is_night_preset = is_fm4 && (tod_preset == world::IblTodPreset::kNight);
    const PostSettings ps = build_session_post_settings(
        cfg, has_tod, tod_system, tod_state, zone_blender, backend->lighting(), sky_sample, is_night_preset,
        showroom_mode, active_lut, is_cockpit, vp, cam_proj, dt_sec, elapsed_sec, apply_fh2_retail_render_calibration);
    renderer.set_post_settings(ps);

    if (has_tod) {
      gpu_host.set_moon_phase(tod_clock.moon_phase());
    }
    if (has_tod && has_fh2_lut) {
      gpu_host.set_external_post_lut_active(true);
      const bool reset_lut = !have_uploaded_fh2_lut || cfg.headless;
      if (!have_uploaded_fh2_lut || zone_idx != last_lut_zone ||
          std::fabs(tod_state.day_color_grade - last_lut_day) > 0.005f ||
          std::fabs(tod_state.night_color_grade - last_lut_night) > 0.005f) {
        last_lut_zone = zone_idx;
        last_lut_day = tod_state.day_color_grade;
        last_lut_night = tod_state.night_color_grade;
        target_post_lut = world::ColorLut16::blend(tod_system.zones.day_lut_for(zone_idx),
                                                   tod_system.zones.night_lut_for(zone_idx),
                                                   tod_state.day_color_grade, tod_state.night_color_grade);
        if (reset_lut) {
          lut_blender.snap(target_post_lut);
          have_uploaded_fh2_lut = true;
          post_lut_blending = false;
          renderer.set_post_lut(lut_blender.current.rgba);
        } else {
          post_lut_blending = true;
        }
      }
      if (post_lut_blending && have_uploaded_fh2_lut && dt_sec > 0.0f) {
        const float zone_lerp_s =
            (zone_idx >= 0 && size_t(zone_idx) < tod_system.zones.zones.size())
                ? std::max(tod_system.zones.zones[size_t(zone_idx)].lerp_time, 1.0f)
                : 15.0f;
        const float lut_tau = std::clamp(zone_lerp_s * 0.20f, 2.0f, 4.0f);
        const float lut_dt = std::clamp(dt_sec, 0.0f, 0.25f);
        if (lut_blender.update(target_post_lut, lut_dt, lut_tau, false)) {
          renderer.set_post_lut(lut_blender.current.rgba);
        }
        if (lut_blender.settled(target_post_lut, 0.25f)) {
          lut_blender.snap(target_post_lut);
          renderer.set_post_lut(target_post_lut.rgba);
          post_lut_blending = false;
        }
      }
    }
  };

  std::vector<world::SkidVertex> asphalt_skids;
  std::vector<world::SkidVertex> rut_skids;
  std::vector<world::SkidVertex> racing_line_verts;
  std::vector<CheckpointArchGpuPose> frame_checkpoints;
  std::vector<world::SkidVertex> gps_ribbon_tris;
  std::vector<world::ParticleSprite> alpha_sprites;
  std::vector<world::ParticleSprite> add_sprites;
  std::vector<world::DebrisVertex> debris_tris;
  std::vector<world::DebrisVertex> anim_debris;
  std::vector<world::SpectatorVertex> spec_verts;
  std::vector<std::array<float, 4>> spec_shadows;
  auto push_frame_vfx = [&](const std::array<float, 3>& cam_eye, float sim_time_s) {
    skid_sys.build_geometry(asphalt_skids, rut_skids);
    particle_sys.build_sprites(cam_eye, alpha_sprites, add_sprites);
    if (!board_debris.empty()) {
      alpha_sprites.reserve(alpha_sprites.size() + board_debris.size());
      add_sprites.reserve(add_sprites.size() + board_debris.size() / 2u + 1u);
      for (const auto& bp : board_debris) {
        const float t = std::clamp(bp.age / std::max(bp.life, 0.01f), 0.0f, 1.0f);
        const float fade = (t < 0.65f) ? 1.0f : std::clamp((1.0f - t) / 0.35f, 0.0f, 1.0f);
        world::ParticleSprite sp{};
        sp.pos = bp.pos;
        sp.vel = bp.vel;
        sp.size_x = bp.size_x;
        sp.size_y = bp.size_y;
        sp.spin_rad = bp.spin;
        sp.soft_depth_m = 0.0f;
        if (bp.is_gold) {
          sp.rgba = {1.0f, 0.80f, 0.16f, 0.96f * fade};
        } else {
          sp.rgba = {0.76f, 0.54f, 0.28f, 0.94f * fade};
        }
        sp.additive = false;
        sp.velocity_aligned = false;
        alpha_sprites.push_back(sp);

        if (bp.is_gold && t < 0.72f) {
          world::ParticleSprite gl = sp;
          gl.size_x = bp.size_x * 0.70f;
          gl.size_y = bp.size_y * 0.85f;
          gl.rgba = {1.0f, 0.92f, 0.48f, 0.72f * fade};
          gl.additive = true;
          add_sprites.push_back(gl);
        }
      }
    }

    frame_checkpoints.clear();
    gps_ribbon_tris.clear();
    if (is_fh2 && !showroom_mode && !vehicles.empty()) {
      if (fh2_map_waypoint_active && !fh2_h2h.active()) {
        const drive::Vec3 vp = vehicles[0]->position();
        if (std::hypot(vp.x - fh2_map_waypoint_pos[0], vp.z - fh2_map_waypoint_pos[2]) < 35.0) {
          fh2_map_waypoint_active = false;
        }
      }
      const bool active_event_mode =
          (total_cars > 1u) || (mode_lo == "race") || (mode_lo == "championship") || (mode_lo == "showcase") ||
          (mode_lo == "bucketlist") || showcase_dir.active() || fh2_intro_active ||
          (fh2_session && (fh2_session->championship().is_active() || fh2_session->bucket_list().is_active()));
      const bool suppress_free_roam_ribbon =
          photo_mode.active() || (!active_event_mode && !fh2_map_waypoint_active && !fh2_h2h.active());
      CheckpointArchGpuPose h2h_fin_arch{};
      const CheckpointArchGpuPose* h2h_arch_ptr = nullptr;
      if (fh2_h2h.active()) {
        const drive::Vec3 hfin = fh2_h2h.finish_pos();
        double fin_y = hfin.y;
        (void)backend->collision().sample_height(hfin.x, hfin.z, fin_y);
        h2h_fin_arch.center = {float(hfin.x), float(fin_y), float(hfin.z)};
        h2h_fin_arch.heading_rad = float(fh2_h2h.finish_heading_rad());
        h2h_fin_arch.width_m = 16.0f;
        h2h_fin_arch.accent_rgb = {0.96f, 0.16f, 0.78f};  // Vivid Horizon Head-to-Head Magenta
        h2h_fin_arch.is_finish = true;
        h2h_arch_ptr = &h2h_fin_arch;
      }
      build_fh2_checkpoints_and_gps(*vehicles[0], backend->collision(), racing_line, fh2_session.get(),
                                    active_event_mode, mode_lo, fh2_map_waypoint_active, fh2_map_waypoint_pos,
                                    suppress_free_roam_ribbon, float(vfx_time), frame_checkpoints, gps_ribbon_tris,
                                    alpha_sprites, add_sprites, h2h_arch_ptr);
    }

    gpu_host.set_vfx(asphalt_skids, rut_skids, alpha_sprites, add_sprites, particle_sys.used_textures());
    gpu_host.set_checkpoints(frame_checkpoints);
    gpu_host.set_gps_ribbon(gps_ribbon_tris);

    debris_tris.clear();
    if (smash_world_loaded && !showroom_mode) {
      smash_world.build_debris_mesh(debris_tris);
    }
    if (anim_world_loaded && !showroom_mode) {
      spec_verts.clear();
      spec_shadows.clear();
      anim_world.build_spectator_mesh(cam_eye[0], cam_eye[1], cam_eye[2], sim_time_s, ground, spec_verts,
                                      &spec_shadows);
      gpu_host.set_spectator_mesh(spec_verts, spec_shadows);

      anim_debris.clear();
      anim_world.build_mesh(cam_eye[0], cam_eye[1], cam_eye[2], sim_time_s, ground, anim_debris, true, false);
      if (!anim_debris.empty()) {
        debris_tris.insert(debris_tris.end(), anim_debris.begin(), anim_debris.end());
      }
    }
    gpu_host.set_debris_mesh(debris_tris);

    racing_line_verts.clear();
    if (!showroom_mode && !photo_mode.active() && racing_line && assists_cfg.suggested_line != SuggestedLineMode::kOff) {
      const drive::Vec3 p = vehicles[0]->position();
      const auto sampler = [&](double x, double z, double& out_y) -> bool {
        return backend->collision().sample_height(x, z, out_y);
      };
      const double line_speed = std::max(std::fabs(vehicles[0]->speed()), 34.0);
      const RacingLineMesh rl = build_3d_racing_line_ribbon(
          *racing_line, {float(p.x), float(p.y), float(p.z)}, line_speed, assists_cfg.suggested_line, sampler, 260.0,
          3.0);
      const size_t node_count = rl.vertices.size() / 2u;
      std::vector<float> node_arc_s(node_count, 0.0f);
      for (size_t k = 1; k < node_count; ++k) {
        const auto& l0 = rl.vertices[(k - 1u) * 2u + 0u].pos;
        const auto& r0 = rl.vertices[(k - 1u) * 2u + 1u].pos;
        const auto& l1 = rl.vertices[k * 2u + 0u].pos;
        const auto& r1 = rl.vertices[k * 2u + 1u].pos;
        const float dx = 0.5f * (l1[0] + r1[0]) - 0.5f * (l0[0] + r0[0]);
        const float dy = 0.5f * (l1[1] + r1[1]) - 0.5f * (l0[1] + r0[1]);
        const float dz = 0.5f * (l1[2] + r1[2]) - 0.5f * (l0[2] + r0[2]);
        node_arc_s[k] = node_arc_s[k - 1u] + std::sqrt(dx * dx + dy * dy + dz * dz);
      }
      racing_line_verts.reserve(rl.indices.size());
      for (uint32_t idx : rl.indices) {
        if (idx >= rl.vertices.size()) continue;
        const auto& rv = rl.vertices[idx];
        const size_t node_i = size_t(idx / 2u);
        const float lat_u = (idx & 1u) ? 1.0f : -1.0f;
        const float arc_s = (node_i < node_arc_s.size()) ? node_arc_s[node_i] : 0.0f;
        world::SkidVertex sv{};
        sv.pos = rv.pos;
        sv.normal = {0.0f, 1.0f, 0.0f};
        sv.uv = {lat_u, arc_s};
        sv.rgba[0] = uint8_t(std::clamp(rv.rgba[0] * 255.0f, 0.0f, 255.0f));
        sv.rgba[1] = uint8_t(std::clamp(rv.rgba[1] * 255.0f, 0.0f, 255.0f));
        sv.rgba[2] = uint8_t(std::clamp(rv.rgba[2] * 255.0f, 0.0f, 255.0f));
        sv.rgba[3] = uint8_t(std::clamp(rv.rgba[3] * 255.0f, 0.0f, 255.0f));
        racing_line_verts.push_back(sv);
      }
    }
    gpu_host.set_racing_line(racing_line_verts);
  };

  auto build_fh2_retail_menu_ctx = [&](double anim_time_sec) -> Fh2RetailMenuContext {
    Fh2RetailMenuContext mctx{};
    mctx.hub_name = active_fh2_hub_name();
    mctx.car_name = active_car_label;
    mctx.car_pi = game_shell.active_car_pi();
    mctx.car_class = MultiGameShell::class_letter_for_pi(game_id, mctx.car_pi);
    mctx.player_name = "HORIZON DRIVER";
    mctx.credits = fh2_session ? fh2_session->progression().credits() : int64_t(game_shell.credits());
    mctx.driver_level = fh2_session ? fh2_session->progression().driver_level() : int(game_shell.driver_level());
    const auto* cc = catalog ? catalog->find_car_by_media(car_stats.media_name) : nullptr;
    const drive::Vec3 vp0 = vehicles.empty() ? drive::Vec3{} : vehicles[0]->position();
    apply_fh2_mirror_to_menu_ctx(fh2_retail_mirror, have_fh2_retail_mirror, cc ? cc->year : 0, vp0.x, vp0.z, mctx);
    mctx.anim_time = anim_time_sec;
    mctx.lang = canonical_lang;
    mctx.vfs = &vfs;
    mctx.loc = &loc;
    mctx.pause_tab = game_shell.fh2_pause_tab();
    mctx.pause_tile = int(game_shell.main_cursor());
    mctx.pending_wheelspins = game_shell.context().fh2_pending_wheelspins;
    mctx.last_wheelspin_label = game_shell.context().fh2_last_wheelspin_label;
    mctx.post_race = &game_shell.post_race();

    mctx.speed_traps_cleared = 0;
    mctx.speed_traps_total = int(fh2_speed_traps.size());
    mctx.map_player_x = float(vp0.x);
    mctx.map_player_z = float(vp0.z);
    if (fh2_session) {
      const auto hs = fh2_session->hud_summary();
      const auto& cat = fh2_session->catalog();
      const auto* st = fh2_session->collectibles().speed_tracker();
      mctx.wristband_tier = std::max(1, fh2_session->progression().wristband_tier() + 1);
      mctx.boards_smashed = hs.bonus_boards_smashed;
      mctx.boards_total = std::max(1, fh2_session->collectibles().total_boards());
      mctx.barns_found = hs.barns_collected;
      mctx.barns_total = std::max(1, fh2_session->collectibles().total_barns());
      mctx.speed_traps_cleared = int(hs.speed_traps_cleared);
      mctx.speed_traps_total = int(cat.speed_activities.traps.size());
      const int64_t ft_cost = fh2_session->fast_travel_cost_cr();
      mctx.fast_travel_free = (ft_cost <= 0) || (hs.fast_travel_boards_smashed >= 50);
      mctx.fast_travel_cost_cr = mctx.fast_travel_free ? 0 : ft_cost;
      if (fh2_session->navigation().ready() && !fh2_session->navigation().roads().roads().empty()) {
        mctx.nav_roads = &fh2_session->navigation().roads();
      }
      if (fh2_session->navigation().gps_navigator().active()) {
        fh2_session->navigation().gps_navigator().remaining_polyline(mctx.gps_route, 4000.0);
      }

      // Populate full map POI set: 6 hubs + Festival Hub, 27 speed traps, 12 speed zones,
      // 10 barn finds, 150 real GameObjs.xml bonus boards, and 30 bucket lists.
      const auto& hub_prog = fh2_session->road_trip().hub_progress();
      const auto& barn_defs = fh2_session->collectibles().barn_defs();
      const auto& barn_states = fh2_session->collectibles().barn_states();
      const auto& boards = cat.bonus_boards;
      const auto& smashed = fh2_session->collectibles().board_smashed_flags();
      mctx.map_pois.reserve(cat.hubs.size() + 1u + cat.speed_activities.traps.size() +
                            cat.speed_activities.zones.size() + barn_defs.size() + boards.size() +
                            cat.bucket_lists.size());
      bool has_festival_anchor_poi = false;
      for (size_t hi = 0; hi < cat.hubs.size(); ++hi) {
        const auto& hub = cat.hubs[hi];
        Fh2RetailMapPoi poi{};
        poi.x = hub.position[0];
        poi.z = hub.position[2];
        poi.kind = hub.is_festival_central ? 6u : 0u;
        poi.completed = (hi < hub_prog.size() && hub_prog[hi].visited);
        poi.label = resolve_localized_text(hub.display_name, hub.display_name);
        if (std::hypot(hub.position[0] - shift::games::fh2::Fh2Catalog::kFestivalHubAnchor[0],
                       hub.position[2] - shift::games::fh2::Fh2Catalog::kFestivalHubAnchor[2]) < 120.0) {
          has_festival_anchor_poi = true;
        }
        mctx.map_pois.push_back(std::move(poi));
      }
      if (!has_festival_anchor_poi) {
        Fh2RetailMapPoi fest{};
        fest.x = shift::games::fh2::Fh2Catalog::kFestivalHubAnchor[0];
        fest.z = shift::games::fh2::Fh2Catalog::kFestivalHubAnchor[2];
        fest.kind = 6u;
        fest.completed = false;
        fest.label = "Horizon Festival";
        mctx.map_pois.push_back(std::move(fest));
      }
      for (const auto& t : cat.speed_activities.traps) {
        Fh2RetailMapPoi poi{};
        poi.x = t.gate.center[0];
        poi.z = t.gate.center[2];
        poi.kind = 1u;
        poi.completed = (st != nullptr && st->best_trap_mph(t.id) > 0.0);
        poi.label = t.display_name.empty() ? "Speed Trap" : t.display_name;
        mctx.map_pois.push_back(std::move(poi));
      }
      for (const auto& z : cat.speed_activities.zones) {
        Fh2RetailMapPoi poi{};
        poi.x = z.midpoint[0];
        poi.z = z.midpoint[2];
        poi.kind = 1u;
        poi.completed = (st != nullptr && st->best_zone_mph(z.id) > 0.0);
        poi.label = z.display_name.empty() ? "Speed Zone" : z.display_name;
        mctx.map_pois.push_back(std::move(poi));
      }
      for (size_t bi = 0; bi < barn_defs.size(); ++bi) {
        const auto& b = barn_defs[bi];
        const auto bst = (bi < barn_states.size()) ? barn_states[bi].state : shift::games::fh2::Fh2BarnState::kNotSpawned;
        Fh2RetailMapPoi poi{};
        poi.x = b.position[0];
        poi.z = b.position[2];
        poi.kind = 2u;
        poi.completed = (bst == shift::games::fh2::Fh2BarnState::kCollected);
        poi.label = resolve_car_label(b.car_media);
        if (poi.label.empty()) poi.label = b.car_name;
        mctx.map_pois.push_back(std::move(poi));
      }
      for (size_t bi = 0; bi < boards.size(); ++bi) {
        const auto& bd = boards[bi];
        Fh2RetailMapPoi poi{};
        poi.x = bd.position[0];
        poi.z = bd.position[2];
        poi.kind = (bd.kind == shift::games::fh2::Fh2BonusBoardKind::kFastTravel) ? 4u : 3u;
        poi.completed = (bi < smashed.size() && smashed[bi] != 0);
        poi.label = (bd.kind == shift::games::fh2::Fh2BonusBoardKind::kFastTravel) ? "Fast Travel Board" : "XP Board";
        mctx.map_pois.push_back(std::move(poi));
      }
      for (const auto& bl : cat.bucket_lists) {
        Fh2RetailMapPoi poi{};
        poi.x = bl.start_pos[0];
        poi.z = bl.start_pos[2];
        poi.kind = 5u;
        poi.completed = fh2_session->bucket_list().is_completed(bl.id);
        poi.label = resolve_localized_text(bl.name, bl.name);
        mctx.map_pois.push_back(std::move(poi));
      }
    }
    mctx.hubs_unlocked = std::max(1, game_shell.context().fh2_championships_done + 1);
    mctx.championships_won = game_shell.context().fh2_championships_done;
    mctx.skill_points_avail = game_shell.context().fh2_skill_points;
    const size_t tip_cnt = ui4_host.loading_tip_count();
    mctx.loading_tip_index = (tip_cnt > 0u) ? int(size_t(std::max(0.0, anim_time_sec / 6.0)) % tip_cnt) : 0;
    mctx.loading_bg_index = int(size_t(std::max(0.0, anim_time_sec / 8.0)) % 8u);
    if (tip_cnt > 0u) {
      const auto [tk, bk] = ui4_host.loading_tip_keys(size_t(mctx.loading_tip_index));
      if (auto t = loc.resolve(tk); t && !t->empty()) mctx.loading_title = *t;
      if (auto b = loc.resolve(bk); b && !b->empty()) mctx.loading_tip = *b;
    }
    if (const auto* ev = game_shell.selected_event()) {
      mctx.loading_event = ev->title;
    }
    static constexpr const char* kRivalNames[8] = {"HORIZON DRIVER", "M. ROSSI",  "D. DARIUS",  "S. BENNETT",
                                                   "L. MOREAU",      "A. CONTI",  "K. TAKAHASHI", "E. VOGEL"};
    struct GridSortEntry {
      RaceHudRow row;
      std::string car;
      std::string cls;
      int pi = 700;
    };
    const size_t n_grid = std::max<size_t>(1u, total_cars);
    std::vector<GridSortEntry> sorted_grid;
    sorted_grid.reserve(n_grid);
    for (size_t i = 0; i < n_grid; ++i) {
      GridSortEntry e{};
      const auto* rp = (racing_line && i < total_cars) ? director.racer(i) : nullptr;
      e.row.place = rp ? int(rp->position) : int(i + 1);
      e.row.player = (i == 0);
      e.row.name = kRivalNames[i % 8u];
      const std::string cmedia = (i < car_media_names.size()) ? car_media_names[i] : active_car_label;
      e.car = (i == 0) ? active_car_label : resolve_car_label(cmedia);
      e.pi = (i == 0) ? mctx.car_pi : std::clamp(mctx.car_pi - int(i) * 8, 300, 999);
      e.cls = MultiGameShell::class_letter_for_pi(game_id, e.pi);
      sorted_grid.push_back(std::move(e));
    }
    std::sort(sorted_grid.begin(), sorted_grid.end(),
              [](const GridSortEntry& a, const GridSortEntry& b) { return a.row.place < b.row.place; });
    mctx.grid_rows.reserve(n_grid);
    mctx.grid_cars.reserve(n_grid);
    mctx.grid_classes.reserve(n_grid);
    mctx.grid_pis.reserve(n_grid);
    for (auto& e : sorted_grid) {
      mctx.grid_rows.push_back(std::move(e.row));
      mctx.grid_cars.push_back(std::move(e.car));
      mctx.grid_classes.push_back(std::move(e.cls));
      mctx.grid_pis.push_back(e.pi);
    }
    if (const auto* rp0 = racing_line ? director.racer(0) : nullptr) {
      mctx.post_race_place = std::max(1, int(rp0->position));
      mctx.post_race_time_s = vehicles.empty() ? 0.0 : vehicles[0]->time();
    }
    const auto& pr = game_shell.post_race();
    if (pr.base_cr > 0u || pr.xp_earned > 0u) {
      mctx.post_race_place = std::max(1, int(pr.finish_position));
      mctx.post_race_cr_award = int64_t(pr.base_cr + pr.assist_bonus_cr + pr.clean_bonus_cr);
      mctx.post_race_xp_award = int64_t(pr.xp_earned);
      if (pr.best_lap_s > 0.0) mctx.post_race_time_s = pr.best_lap_s;
    } else {
      mctx.post_race_cr_award = 18500;
      mctx.post_race_xp_award = 3200;
    }
    return mctx;
  };

  auto find_fh2_nearby_bucket_list = [&](double px, double pz) -> const shift::games::fh2::Fh2BucketListDef* {
    if (!is_fh2 || !fh2_session) return nullptr;
    const int direct_id = fh2_session->bucket_list().find_nearby_trigger({px, 0.0, pz});
    if (direct_id > 0) {
      return fh2_session->catalog().find_bucket_list(direct_id);
    }
    const shift::games::fh2::Fh2BucketListDef* best = nullptr;
    double best_d = 35.0;
    for (const auto& bl : fh2_session->bucket_list().definitions()) {
      const double d = std::hypot(px - bl.start_pos[0], pz - bl.start_pos[2]);
      if (d <= best_d) {
        best_d = d;
        best = &bl;
      }
    }
    return best;
  };

  auto find_fh2_nearby_festival_or_hub = [&](double px, double pz, std::string& out_label) -> bool {
    if (!is_fh2 || !fh2_session) return false;
    const auto& anchor = shift::games::fh2::Fh2Catalog::kFestivalHubAnchor;
    if (std::hypot(px - anchor[0], pz - anchor[2]) < 55.0) {
      out_label = "HORIZON FESTIVAL";
      return true;
    }
    for (const auto& hub : fh2_session->catalog().hubs) {
      if (std::hypot(px - hub.position[0], pz - hub.position[2]) < 55.0) {
        out_label = upper_ascii(resolve_localized_text(hub.display_name, hub.display_name));
        return true;
      }
    }
    return false;
  };

  auto build_mode_overlay = [&](bool capture_clean_photo) -> HudModeOverlay {
    HudModeOverlay ov{};
    ov.is_showroom = showroom_mode;
    if (capture_clean_photo) {
      ov.hide_all_hud = true;
      return ov;
    }
    if (!showroom_mode) {
      ov.abs_enabled = assists_cfg.abs;
      ov.tcs_enabled = assists_cfg.tcs;
      ov.stm_enabled = assists_cfg.stm;
      ov.abs_active = assists_cfg.abs && last_assist_tel.abs_active;
      ov.tcs_active = assists_cfg.tcs && last_assist_tel.tcs_active;
      ov.stm_active = assists_cfg.stm && last_assist_tel.stm_active;
      ov.rpm_rate = player_rpm_rate;
      ov.last_lap_s = player_last_lap_s;
      const std::string cd_lbl = race_flow.countdown_label();
      if (!cd_lbl.empty()) {
        ov.in_countdown = true;
        if (cd_lbl == "3") ov.countdown_digit = 3;
        else if (cd_lbl == "2") ov.countdown_digit = 2;
        else if (cd_lbl == "1") ov.countdown_digit = 1;
        else ov.countdown_digit = 0;
        ov.countdown_remaining_s =
            std::max(0.0, (1.0 - double(race_flow.countdown_progress_01())) * RaceFlowController::kCountdownDurationSec);
      }
      char abuf[96];
      const char* lstr = (assists_cfg.suggested_line == SuggestedLineMode::kFull)          ? "FULL"
                         : (assists_cfg.suggested_line == SuggestedLineMode::kBrakingOnly) ? "BRAKE"
                                                                                           : "OFF";
      std::snprintf(abuf, sizeof(abuf), "ABS:%s TCS:%s STM:%s LINE:%s +%d%%CR",
                    assists_cfg.abs ? (last_assist_tel.abs_active ? "ACT" : "ON") : "OFF",
                    assists_cfg.tcs ? (last_assist_tel.tcs_active ? "ACT" : "ON") : "OFF",
                    assists_cfg.stm ? (last_assist_tel.stm_active ? "ACT" : "ON") : "OFF", lstr,
                    difficulty_cr_bonus_pct(assists_cfg));
      ov.assist_badge = abuf;

      if (is_fh2) {
        if (speed_trap_flash_timer > 0.0f) {
          ov.speed_trap_flash_alpha = std::clamp(speed_trap_flash_timer / 0.45f, 0.0f, 1.0f);
        }
        if (speed_trap_banner_timer > 0.0f) {
          ov.show_speed_trap_banner = true;
          ov.speed_trap_kmh = speed_trap_banner_kmh;
          ov.speed_trap_pb = speed_trap_banner_pb;
          ov.speed_trap_alpha = std::clamp(std::min(speed_trap_banner_timer / 0.45f, 1.0f), 0.0f, 1.0f);
          const double disp_spd = cfg.metric_units ? speed_trap_banner_kmh : (speed_trap_banner_kmh * 0.621371);
          const char* unit_lbl = cfg.metric_units ? "KM/H" : "MPH";
          const char* kind_lbl = speed_trap_banner_is_zone ? "SPEED ZONE" : "SPEED TRAP";
          char stbuf[160];
          if (speed_trap_banner_pb) {
            std::snprintf(stbuf, sizeof(stbuf), "%s  //  %.1f %s  -  NEW PERSONAL BEST", kind_lbl, disp_spd,
                          unit_lbl);
          } else {
            std::snprintf(stbuf, sizeof(stbuf), "%s  //  %.1f %s", kind_lbl, disp_spd, unit_lbl);
          }
          ov.speed_trap_title = stbuf;
          ov.speed_trap_detail = speed_trap_banner_name;
        } else if (fh2_session) {
          const auto hs_sz = fh2_session->hud_summary();
          if (hs_sz.speed_zone_active) {
            ov.show_speed_trap_banner = true;
            ov.speed_trap_kmh = hs_sz.active_speed_zone_avg_kmh;
            ov.speed_trap_pb = false;
            ov.speed_trap_alpha = 1.0f;
            const double disp_avg =
                cfg.metric_units ? hs_sz.active_speed_zone_avg_kmh : (hs_sz.active_speed_zone_avg_kmh * 0.621371);
            const char* unit_lbl = cfg.metric_units ? "KM/H" : "MPH";
            char szbuf[160];
            std::snprintf(szbuf, sizeof(szbuf), "SPEED ZONE ACTIVE  //  AVG %.1f %s", disp_avg, unit_lbl);
            ov.speed_trap_title = szbuf;
            ov.speed_trap_detail = hs_sz.active_speed_zone_name.empty()
                                       ? std::string("STAY ON ROAD THROUGH EXIT GATE")
                                       : (upper_ascii(hs_sz.active_speed_zone_name) + "  -  STAY ON ROAD");
          }
        }
        if (board_toast_timer > 0.0f && !board_toast_title.empty()) {
          ov.show_board_toast = true;
          ov.board_toast_alpha = std::clamp(std::min(board_toast_timer / 0.45f, 1.0f), 0.0f, 1.0f);
          ov.board_toast_title = board_toast_title;
          ov.board_toast_detail = board_toast_detail;
        }
        if (fh2_skill_chain.base_score > 0) {
          const bool song_active = fh2_session ? fh2_session->hud_summary().skill_song_active : false;
          ov.show_skill_chain = true;
          ov.skill_chain_label = fh2_skill_chain.last_skill_label;
          ov.skill_chain_points = fh2_skill_chain.base_score;
          ov.skill_chain_mult = float(fh2_skill_chain.multiplier * (song_active ? 2.0 : 1.0));
          ov.skill_chain_timer_01 = fh2_skill_chain.combo_timer_remaining_01();
          ov.skill_chain_song_active = song_active;
        }
        if (fh2_skill_chain.banked_toast_timer > 0.0f && !fh2_skill_chain.banked_toast_title.empty()) {
          ov.show_skill_banked_toast = true;
          ov.skill_banked_alpha =
              std::clamp(std::min(fh2_skill_chain.banked_toast_timer / 0.40f, 1.0f), 0.0f, 1.0f);
          ov.skill_banked_title = fh2_skill_chain.banked_toast_title;
          ov.skill_banked_detail = fh2_skill_chain.banked_toast_detail;
        }
        if (fast_travel_banner_timer > 0.0f && !fast_travel_banner_title.empty()) {
          ov.show_fast_travel_banner = true;
          ov.fast_travel_alpha = std::clamp(std::min(fast_travel_banner_timer / 0.45f, 1.0f), 0.0f, 1.0f);
          ov.fast_travel_title = fast_travel_banner_title;
          ov.fast_travel_detail = fast_travel_banner_detail;
        }
        if (radio_toast_timer > 0.0f && !radio_toast_station.empty()) {
          ov.show_radio_toast = true;
          ov.radio_station = radio_toast_station;
          ov.radio_track = radio_toast_track;
          ov.radio_toast_alpha = std::clamp(std::min(radio_toast_timer / 0.45f, 1.0f), 0.0f, 1.0f);
        }
      }
    }
    if (photo_mode.active()) {
      ov.show_banner = true;
      ov.banner_title = photo_mode.status_summary();
      ov.banner_detail = "MOUSE/WASD: ORBIT/DOLLY  -  F: PRESET  -  ENTER: SAVE PNG  -  F6: EXIT";
      ov.banner_accent = ui::rgba(72, 188, 252, 255);
    } else if (rewind_buf.is_rewinding_or_preview()) {
      ov.show_banner = true;
      const bool paused_preview = (rewind_buf.rewind_flow_state() == RewindFlowState::kPausedPreview);
      ov.banner_title =
          paused_preview ? "REWIND PAUSED  //  [A] RESUME   [Y] REWIND MORE   [B] CANCEL" : "REWINDING...";
      char rbuf[128];
      std::snprintf(rbuf, sizeof(rbuf), "T=%.2FS  (WINDOW %.2FS..%.2FS - %zu FRAMES)",
                    rewind_buf.current_scrub_time_s(), rewind_buf.oldest_time_s(), rewind_buf.newest_time_s(),
                    rewind_buf.frame_count());
      ov.banner_detail = rbuf;
      ov.banner_progress = rewind_buf.scrub_progress_01();
      ov.banner_accent = ui::rgba(246, 178, 36, 255);
    } else if (racing_line && director.racer(0) && director.racer(0)->missed_checkpoint) {
      const double rem_s = std::max(
          0.0, race::RaceDirector::kMissedCheckpointResetDelayS - director.racer(0)->missed_checkpoint_timer_s);
      char mcbuf[128];
      std::snprintf(mcbuf, sizeof(mcbuf), "AUTO-RESET TO LAST CHECKPOINT IN %.1FS", rem_s);
      ov.show_banner = true;
      ov.banner_top_right = false;
      ov.banner_title = "MISSED CHECKPOINT - PRESS Y TO REWIND";
      ov.banner_detail = mcbuf;
      ov.banner_progress = std::clamp(float(rem_s / race::RaceDirector::kMissedCheckpointResetDelayS), 0.0f, 1.0f);
      ov.banner_accent = ui::rgba(236, 56, 48, 255);
    } else if (replay_dir.is_active()) {
      ov.show_banner = true;
      char rtitle[96];
      std::snprintf(rtitle, sizeof(rtitle), "REPLAY DIRECTOR - %s (%.2fX)",
                    replay_camera_mode_name(replay_dir.camera_mode()), replay_dir.speed());
      ov.banner_title = rtitle;
      char rdet[128];
      std::snprintf(rdet, sizeof(rdet), "T=%.2FS / %.2FS  -  TV PODS: %zu  -  C: CAMERA  -  F7: EXIT",
                    replay_dir.playback_time_s(), replay_dir.end_time_s(), replay_dir.track_cameras().size());
      ov.banner_detail = rdet;
      ov.banner_progress = replay_dir.normalized_time_01();
      ov.banner_accent = ui::rgba(56, 206, 134, 255);
    } else if (showcase_dir.active()) {
      ov.show_banner = true;
      ov.banner_top_right = true;
      const auto* sev = showcase_dir.active_event();
      if (sev) {
        char stitle[128];
        const int pct = std::clamp(int(std::round(showcase_dir.progress_01() * 100.0f)), 0, 100);
        std::snprintf(stitle, sizeof(stitle), "SHOWCASE: %s [%s] %d%%", sev->rival_vehicle.c_str(),
                      sev->hub.c_str(), pct);
        ov.banner_title = stitle;
      } else {
        ov.banner_title = showcase_dir.hud_banner();
      }
      ov.banner_detail = showcase_dir.using_real_recording()
                             ? "HORIZON SHOWCASE - FLYBY ACTIVE - BEAT THE RIVAL"
                             : "HORIZON SHOWCASE - FESTIVAL EVENT - BEAT THE RIVAL";
      ov.banner_progress = showcase_dir.progress_01();
      ov.banner_accent = ui::rgba(246, 152, 24, 255);
    } else if (is_fh2 && fh2_session && fh2_session->championship().is_active() && fh2_champ_next_stage_ready) {
      const auto& ch = fh2_session->championship();
      const int stg_tot = std::max(1, int(ch.total_stages()));
      const int done_stg = std::clamp(fh2_champ_last_completed_stage, 1, stg_tot);
      char ctitle[128];
      std::snprintf(ctitle, sizeof(ctitle), "STAGE %d/%d COMPLETE  //  NEXT STAGE READY", done_stg, stg_tot);
      ov.show_banner = true;
      ov.banner_top_right = false;
      ov.banner_title = ctitle;
      ov.banner_detail = "PRESS [X] OR [ENTER] TO LAUNCH NEXT CHAMPIONSHIP STAGE";
      ov.banner_progress = float(done_stg) / float(stg_tot);
      ov.banner_accent = ui::rgba(250, 184, 28, 255);
    } else if (is_fh2 && fh2_session && fh2_session->championship().is_active()) {
      const auto& ch = fh2_session->championship();
      const auto* rp0 = racing_line ? director.racer(0) : nullptr;
      const uint32_t pos = rp0 ? rp0->position : 1u;
      int player_pts = 0;
      for (const auto& st : ch.standings()) {
        if (st.is_player) {
          player_pts = st.total_points;
          break;
        }
      }
      if (player_pts == 0) {
        player_pts = shift::games::fh2::championship_points_for_place(int(pos));
      }
      const int stg_num = std::min(int(ch.current_stage_index()) + 1, std::max(1, int(ch.total_stages())));
      const int stg_tot = std::max(1, int(ch.total_stages()));
      char ctitle[128];
      std::snprintf(ctitle, sizeof(ctitle), "CHAMPIONSHIP STAGE %d/%d  //  POS %u/%zu  //  PTS %d", stg_num, stg_tot,
                    pos, total_cars, player_pts);
      std::string cdet = ch.definition().name;
      if (const auto* stg = ch.current_stage()) {
        cdet += "  -  " + stg->name;
      }
      for (char& c : cdet) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
      ov.show_banner = true;
      ov.banner_top_right = true;
      ov.banner_title = ctitle;
      ov.banner_detail = cdet;
      ov.banner_progress =
          (rp0 && racing_line && racing_line->lap_length_m() > 10.0)
              ? std::clamp(float(rp0->lap_distance_m / racing_line->lap_length_m()), 0.0f, 1.0f)
              : (float(stg_num) / float(stg_tot));
      ov.banner_accent = ui::rgba(246, 152, 24, 255);
    } else if (is_fh2 && fh2_h2h.active()) {
      const bool leading = (fh2_h2h.player_dist_to_finish_m() <= fh2_h2h.rival_dist_to_finish_m());
      char htitle[160];
      std::snprintf(htitle, sizeof(htitle), "HEAD-TO-HEAD VS %s  //  %.0fM TO FINISH  //  %s",
                    fh2_h2h.rival_name().c_str(), std::max(0.0, fh2_h2h.player_dist_to_finish_m()),
                    leading ? "LEADING" : "TRAILING");
      ov.show_banner = true;
      ov.banner_top_right = false;
      ov.banner_title = htitle;
      ov.banner_detail = "WIN +5,000 CR & +1,500 XP  -  FOLLOW CYAN GPS TO MAGENTA FINISH ARCH";
      ov.banner_progress = std::clamp(
          1.0f - float(fh2_h2h.player_dist_to_finish_m() / std::max(1.0, fh2_h2h.total_distance_m())), 0.0f, 1.0f);
      ov.banner_accent = ui::rgba(236, 48, 192, 255);
    } else if (is_fh2 && fh2_session && fh2_session->bucket_list().is_active()) {
      const auto& bl = fh2_session->bucket_list();
      const auto* bdef = bl.active_def();
      const double rem = std::max(0.0, bl.time_remaining_s());
      const int mins = int(rem) / 60;
      const double secs = rem - double(mins * 60);
      char tbuf[24];
      std::snprintf(tbuf, sizeof(tbuf), "%02d:%04.1f", mins, secs);
      char btitle[192];
      float prog = float(bl.progress_ratio());
      if (bdef) {
        switch (bdef->objective) {
          case shift::games::fh2::Fh2BucketListObjective::kSpeed: {
            const double tgt_kmh = bdef->target_value * 1.60934;
            const double pk_kmh = std::max(fh2_bl_peak_kmh, bl.current_value() * 1.60934);
            std::snprintf(btitle, sizeof(btitle), "BUCKET LIST #%d  //  SPEED TARGET %.0f KM/H  //  %s  //  PEAK %.0f KM/H",
                          bdef->id, tgt_kmh, tbuf, pk_kmh);
            prog = std::clamp(float(pk_kmh / std::max(1.0, tgt_kmh)), 0.0f, 1.0f);
            break;
          }
          case shift::games::fh2::Fh2BucketListObjective::kSkillScore:
            std::snprintf(btitle, sizeof(btitle), "BUCKET LIST #%d  //  BANK %s SKILL PTS  //  %s  //  %s PTS",
                          bdef->id, format_comma_int(int(bdef->target_value)).c_str(), tbuf,
                          format_comma_int(int(bl.current_value())).c_str());
            break;
          case shift::games::fh2::Fh2BucketListObjective::kDrift:
            std::snprintf(btitle, sizeof(btitle), "BUCKET LIST #%d  //  DRIFT %s PTS  //  %s  //  %s PTS", bdef->id,
                          format_comma_int(int(bdef->target_value)).c_str(), tbuf,
                          format_comma_int(int(bl.current_value())).c_str());
            break;
          case shift::games::fh2::Fh2BucketListObjective::kNearMiss:
            std::snprintf(btitle, sizeof(btitle), "BUCKET LIST #%d  //  NEAR MISS %.0f/%.0f  //  %s", bdef->id,
                          bl.current_value(), bdef->target_value, tbuf);
            break;
          case shift::games::fh2::Fh2BucketListObjective::kTimeToDestination:
            std::snprintf(btitle, sizeof(btitle), "BUCKET LIST #%d  //  REACH DESTINATION  //  %s  //  %.0f%%",
                          bdef->id, tbuf, prog * 100.0f);
            break;
        }
        std::string bdet = bdef->name;
        for (char& c : bdet) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        bdet += "  -  REWARD +" + format_comma_int(int(bdef->reward_credits)) + " CR // +" +
                format_comma_int(bdef->reward_xp) + " XP";
        ov.banner_detail = bdet;
      } else {
        std::snprintf(btitle, sizeof(btitle), "BUCKET LIST ACTIVE  //  %s", tbuf);
        ov.banner_detail = "COMPLETE THE HORIZON BUCKET LIST OBJECTIVE BEFORE TIME EXPIRES";
      }
      ov.show_banner = true;
      ov.banner_top_right = false;
      ov.banner_title = btitle;
      ov.banner_progress = std::clamp(prog, 0.0f, 1.0f);
      ov.banner_accent = ui::rgba(250, 184, 28, 255);
    } else if (is_fh2 && fh2_intro_active) {
      ov.show_banner = true;
      ov.banner_top_right = false;
      ov.banner_title = "HORIZON FESTIVAL ARRIVAL  //  LAMBORGHINI HURACAN LP 610-4  //  FOLLOW GPS TO NICE FESTIVAL";
      ov.banner_detail = "DRIVE TO NICE FESTIVAL OR PRESS [ENTER] TO PICK YOUR HORIZON STARTER CAR";
      ov.banner_progress = std::clamp(float(fh2_intro_driven_m / 280.0), 0.0f, 1.0f);
      ov.banner_accent = ui::rgba(252, 168, 26, 255);
    } else if (is_fh2 && fh2_showdown.active) {
      const double rem_m = vehicles.empty()
                               ? 0.0
                               : std::hypot(vehicles[0]->position().x - fh2_showdown.finish_pos[0],
                                            vehicles[0]->position().z - fh2_showdown.finish_pos[2]);
      char sdt[160];
      std::snprintf(sdt, sizeof(sdt), "CAR MEET SHOWDOWN VS %s  //  %.0fM  //  %.1FS",
                    upper_ascii(fh2_showdown.opponent_name).c_str(), std::max(0.0, rem_m), fh2_showdown.elapsed_s);
      ov.show_banner = true;
      ov.banner_top_right = false;
      ov.banner_title = sdt;
      ov.banner_detail = "HALF-MILE DRAG SHOWDOWN  -  FOLLOW CYAN GPS TO THE FINISH";
      ov.banner_progress =
          std::clamp(1.0f - float(rem_m / std::max(1.0, fh2_showdown.distance_m)), 0.0f, 1.0f);
      ov.banner_accent = ui::rgba(40, 198, 246, 255);
    } else if (is_fh2 && fh2_car_meet_active) {
      std::string up_hub = active_fh2_hub_name();
      for (char& c : up_hub) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
      ov.show_banner = true;
      ov.banner_top_right = false;
      ov.banner_title = "HORIZON CAR MEET  //  " + up_hub + "  //  6 SHOWCASE CARS";
      ov.banner_detail = "PRESS [X] FOR SHOWDOWN  -  [C] ORBIT CAMERA  -  [ESC] HORIZON FESTIVAL MENU";
      ov.banner_progress = -1.0f;
      ov.banner_accent = ui::rgba(40, 198, 246, 255);
    } else if (is_fh2 && fh2_fnf_active && fh2_session && !fh2_session->fnf_events().empty()) {
      const size_t fi = size_t(std::clamp(fh2_fnf_event_idx, 0, int(fh2_session->fnf_events().size()) - 1));
      const auto& fev = fh2_session->fnf_events()[fi];
      std::string ftitle = "FAST & FURIOUS  //  " + fev.title;
      std::string fdet = fev.objective + "  -  REWARD +" + format_comma_int(int(fev.reward_cr)) + " CR";
      for (char& c : ftitle) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
      for (char& c : fdet) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
      ov.show_banner = true;
      ov.banner_top_right = false;
      ov.banner_title = ftitle;
      ov.banner_detail = fdet;
      ov.banner_progress = -1.0f;
      ov.banner_accent = ui::rgba(244, 108, 28, 255);
    } else if (is_fh2 && fh2_session && fh2_session->road_trip().state().active) {
      std::string up_hub = active_fh2_hub_name();
      if (const auto* ahub = fh2_session->road_trip().active_hub()) {
        up_hub = ahub->display_name;
      }
      for (char& c : up_hub) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
      char rtitle[144];
      std::snprintf(rtitle, sizeof(rtitle), "HORIZON ROAD TRIP  //  DESTINATION: %s  //  %.0fM", up_hub.c_str(),
                    std::max(0.0, fh2_session->road_trip().state().distance_remaining_m));
      ov.show_banner = true;
      ov.banner_top_right = false;
      ov.banner_title = rtitle;
      ov.banner_detail = "FOLLOW THE GLOWING CYAN GPS RIBBON TO THE FESTIVAL HUB";
      ov.banner_progress = -1.0f;
      ov.banner_accent = ui::rgba(36, 198, 246, 255);
    } else if (!pit_ctrls.empty()) {
      const PitBannerInfo pb = format_pit_banner(pit_ctrls[0], consumables[0]);
      if (pb.visible) {
        ov.show_banner = true;
        ov.banner_title = pb.title;
        ov.banner_detail = pb.detail;
        ov.banner_progress = pb.progress_01;
        ov.banner_accent = ui::rgba(232, 64, 48, 255);
      }
    }
    // Free-roam interactive proximity prompts (Bucket List 3D triggers & Horizon Festival / Destination Hubs).
    if (!ov.show_banner && is_fh2 && !showroom_mode && fh2_session && !vehicles.empty() && !showcase_dir.active() &&
        !fh2_session->championship().is_active() && !fh2_session->bucket_list().is_active() && !fh2_h2h.active() &&
        !fh2_showdown.active) {
      const drive::Vec3 ppos = vehicles[0]->position();
      if (const auto* bl = find_fh2_nearby_bucket_list(ppos.x, ppos.z)) {
        ov.show_banner = true;
        ov.banner_top_right = false;
        ov.banner_title = "PRESS X TO START BUCKET LIST: " + upper_ascii(resolve_localized_text(bl->name, bl->name));
        std::string hero = resolve_car_label(bl->hero_car_media);
        if (hero.empty()) hero = bl->hero_car_media;
        ov.banner_detail = "HERO CAR: " + upper_ascii(hero) + "  -  REWARD +" +
                           format_comma_int(int(bl->reward_credits)) + " CR";
        ov.banner_progress = -1.0f;
        ov.banner_accent = ui::rgba(250, 184, 28, 255);
      } else {
        std::string hub_lbl;
        if (find_fh2_nearby_festival_or_hub(ppos.x, ppos.z, hub_lbl)) {
          ov.show_banner = true;
          ov.banner_top_right = false;
          ov.banner_title = "PRESS X TO ENTER HORIZON FESTIVAL";
          ov.banner_detail = hub_lbl + "  -  GARAGE, AUTOSHOW, UPGRADES & EVENTS";
          ov.banner_progress = -1.0f;
          ov.banner_accent = ui::rgba(246, 134, 18, 255);
        }
      }
    }
    return ov;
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

  auto should_show_rearview_mirror = [&](bool is_cockpit_cam) -> bool {
    if (showroom_mode || photo_mode.active() || game_shell.is_open() || replay_dir.is_active()) return false;
    if (ui4_host.active_screen() != MultiGameUiScreen::kHud) return false;
    const auto cm = cam_rig.mode();
    return is_cockpit_cam || cm == DriveCameraMode::kCockpit || cm == DriveCameraMode::kHood ||
           cm == DriveCameraMode::kBumper;
  };

  auto update_rearview_mirror = [&](uint32_t w, uint32_t h, bool want_mirror) {
    if (!want_mirror || !gpu_host.has_rearview_mirror() || vehicles.empty()) {
      gpu_host.set_rearview_mirror(false, nullptr, {0.0f, 0.0f, 0.0f});
      return;
    }
    float mx0 = 0.0f, my0 = 0.0f, mx1 = 0.0f, my1 = 0.0f;
    std::array<float, 4> ndc{};
    compute_mirror_layout(w, h, mx0, my0, mx1, my1, ndc);
    float mirror_vp[16];
    std::array<float, 3> mirror_eye{};
    build_rearview_mirror_camera(*vehicles[0], 4.0f, mirror_vp, mirror_eye);
    gpu_host.set_rearview_mirror(true, mirror_vp, mirror_eye, ndc);
  };

  // Continuous in-session live track / hub hot-reload (FM3 circuits & FH2 6 hubs without restarting carview).
  auto reload_world_or_hub = [&](std::string_view target_name, uint32_t target_laps) -> bool {
    if (target_name.empty() || is_third_party) return false;
    std::string rerr;
    if (is_fh2) {
      std::array<float, 3> hpos{};
      float hhead = 0.0f;
      if (!world::try_hub_spawn_for_name(target_name, hpos, &hhead)) return false;
      auto ow = std::make_unique<world::OpenWorldBackend>();
      auto manifest = fh2_mod.default_world_manifest();
      manifest.default_spawn = hpos;
      manifest.default_heading_rad = hhead;
      if (!ow->open_from_vfs(vfs, manifest, hpos[0], hpos[2], 500.0, &rerr)) {
        std::fprintf(stderr, "[%s] hot-reload hub '%.*s' failed: %s\n", badge.c_str(), int(target_name.size()),
                     target_name.data(), rerr.c_str());
        return false;
      }
      renderer.wait_idle();
      world::AnimatedWorldSystem::clear_last_ground(nullptr);
      backend = std::move(ow);
      uploaded_world_gen = backend->visual_generation();
      ground = backend->collision().ground() ? backend->collision().ground() : &fallback_ground;
      if (anim_world_loaded) {
        anim_world.invalidate_spectator_ground_cache();
        anim_world.invalidate_grass_ground_cache();
      }
      if (smash_world_loaded) {
        smash_world.clear_debris();
      }
      if (showcase_dir.active()) {
        showcase_dir.reset();
        gpu_host.clear_showcase_pgeo_model();
      }
      size_t ntris = 0, ntex = 0;
      (void)gpu_host.upload_world(*backend, mat_profile, nullptr, vfs, ntris, ntex, rerr);
      current_hub_name = std::string(target_name);
      track_label = default_world + " (" + current_hub_name + ")";

      const auto sp = backend->manifest().default_spawn;
      double gy = double(sp[1]);
      if (backend->collision().sample_height(double(sp[0]), double(sp[2]), gy)) {
        vehicles[0]->reset(drive::Vec3{double(sp[0]), gy + 0.18, double(sp[2])}, double(hhead));
      } else {
        gy = double(hpos[1]);
        (void)backend->collision().sample_height(double(hpos[0]), double(hpos[2]), gy);
        vehicles[0]->reset(drive::Vec3{double(hpos[0]), gy + 0.18, double(hpos[2])}, double(hhead));
      }
      vehicles[0]->settle_on_ground(*ground);
      if (fh2_session) {
        auto nav_ground_cb = [b = backend.get()](double x, double z, double /*y_hint*/, double& out_y) -> bool {
          return b->collision().sample_height(x, z, out_y);
        };
        if (auto* pop = fh2_session->navigation().traffic_population()) pop->set_ground(nav_ground_cb);
        if (auto* driv = fh2_session->navigation().drivatars()) driv->set_ground(nav_ground_cb);
        const drive::Vec3 p0 = vehicles[0]->position();
        const traffic::P3 tp0{float(p0.x), float(p0.y), float(p0.z)};
        (void)fh2_session->navigation().spawn_drivatar_ahead(tp0, double(hhead), 18.0);
        (void)fh2_session->navigation().spawn_drivatar_ahead(tp0, double(hhead), 36.0);
      }
      if (!showroom_mode && !vehicles.empty()) {
        const drive::Vec3 p0 = vehicles[0]->position();
        const drive::Vec3 f0 = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
        const double h0 = std::atan2(f0.x, f0.z);
        const traffic::Roads* roads_ptr =
            (fh2_session && fh2_session->navigation().ready()) ? &fh2_session->navigation().roads() : nullptr;
        fh2_road_ai.populate_initial(roads_ptr, backend->collision(), p0, h0);
        populate_fh2_speed_traps();
        board_debris.clear();
        sync_fh2_ocean_and_post_zone(/*log_startup=*/true);
      }
      fh2_skill_chain.reset_chain();
      fh2_car_meet_active = false;
      fh2_car_meet_cars.clear();
      fh2_h2h.cancel();
      if (fh2_session) {
        fh2_session->leave_car_meet();
        populate_fh2_shell_career_events();
      }
      sync_fh2_map_selection_to_hub(current_hub_name);
      sync_fh2_shell_and_map_state();
      skid_sys.clear();
      reset_rewind_all();
      zone_blender.initialized = false;
      have_uploaded_fh2_lut = false;
      if (win) {
        const std::string wt = "Shift Engine [" + badge + "] — " + track_label;
        SDL_SetWindowTitle(win, wt.c_str());
      }
      std::printf("[%s] hot-reload hub -> %s (chunks=%zu tris=%zu)\n", badge.c_str(), track_label.c_str(),
                  gpu_host.world_chunk_count(), ntris);
      return true;
    }

    // FM3 / FM4 circuit hot-reload.
    auto ct = std::make_unique<world::CircuitTrackBackend>();
    const auto manifest = is_fm4 ? fm4_mod.circuit_manifest(std::string(target_name), "ribbon_00")
                                 : fm3_mod.circuit_manifest(std::string(target_name), "ribbon_00");
    if (!ct->open_from_vfs(vfs, manifest, /*max_rmb_models=*/0, &rerr)) {
      std::fprintf(stderr, "[%s] hot-reload track '%.*s' failed: %s\n", badge.c_str(), int(target_name.size()),
                   target_name.data(), rerr.c_str());
      return false;
    }
    renderer.wait_idle();
    world::AnimatedWorldSystem::clear_last_ground(nullptr);
    backend = std::move(ct);
    uploaded_world_gen = backend->visual_generation();
    ground = backend->collision().ground() ? backend->collision().ground() : &fallback_ground;
    if (anim_world_loaded) {
      anim_world.invalidate_spectator_ground_cache();
      anim_world.invalidate_grass_ground_cache();
    }
    mlp = race::MlpCircuitData{};
    has_mlp = false;
    mlp_provider.reset();
    racing_line = nullptr;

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
    } else if (is_fm4 && build_fallback_circuit_mlp_from_collision(*backend, manifest.mlp_stem, mlp)) {
      has_mlp = !mlp.line.points.empty();
      if (has_mlp) {
        mlp_provider = std::make_unique<race::MlpRacingLineProvider>(mlp);
        racing_line = mlp_provider.get();
      }
    }
    (void)gpu_host.upload_environment_cubemap(vfs, manifest.cubemap_vpath, sky_sample, rerr);
    size_t ntris = 0, ntex = 0;
    (void)gpu_host.upload_world(*backend, mat_profile, has_mlp ? &mlp : nullptr, vfs, ntris, ntex, rerr);
    if (!has_tod && !is_third_party) {
      has_track_lut = try_load_track_lut_from_vfs(vfs, manifest, track_lut);
      if (has_track_lut && renderer.post()) {
        renderer.set_post_lut(track_lut.rgba);
        gpu_host.set_external_post_lut_active(true);
      } else {
        gpu_host.set_external_post_lut_active(false);
      }
    }

    track_label = std::string(target_name);
    if (racing_line) {
      race::RaceRulesConfig rcfg{};
      rcfg.mode = race::RaceModeKind::kCircuitRace;
      rcfg.total_laps = std::max<uint32_t>(1u, target_laps);
      director.configure(*racing_line, rcfg, total_cars);
      configure_race_director_checkpoints(director, *racing_line, /*is_cross_country=*/false);
      grid = director.build_starting_grid(total_cars, 7.5, 2.1);
      if (total_cars > 2) {
        std::reverse(grid.begin(), grid.end());
        std::swap(grid[0], grid[total_cars / 2]);
      } else if (total_cars == 2) {
        std::reverse(grid.begin(), grid.end());
      }
      brains.clear();
      for (size_t i = 0; i < total_cars; ++i) {
        double gy = grid[i].y;
        double hit_y = 0.0;
        if (backend->collision().sample_height(grid[i].x, grid[i].z, hit_y)) gy = hit_y;
        vehicles[i]->reset(drive::Vec3{grid[i].x, gy + 0.18, grid[i].z}, grid[i].heading_rad);
        vehicles[i]->settle_on_ground(*ground);
        drive::init_consumables(consumables[i], vehicles[i]->params(), tuning, 55.0);
        pit_ctrls[i] = drive::PitStopController{};
        race::AiDriverProfile prof{};
        prof.skill = (i == 0) ? 0.96 : std::clamp(0.84 + double(i % 4) * 0.04, 0.78, 0.98);
        prof.preferred_lane = (i % 2 == 0) ? -0.22 : 0.22;
        auto brain = std::make_unique<race::UnifiedSplineAiBrain>(*racing_line, prof);
        brain->configure_for_vehicle(vehicles[i]->params());
        brains.push_back(std::move(brain));
      }
      build_fallback_pit_splines(*racing_line, pit_in_spline, pit_out_spline);
      replay_dir.set_track_cameras(MultiGameReplayDirector::build_trackside_tv_cameras(*racing_line, 210.0f));
      replay_dir.set_lap_length(float(racing_line->lap_length_m()));
      if (fm3_session) {
        shift::games::fm3::Fm3RaceConfig fm3_rcfg{};
        fm3_rcfg.total_laps = std::max<uint32_t>(1u, target_laps);
        fm3_rcfg.grid_size = total_cars;
        (void)fm3_session->start_mode(shift::games::fm3::Fm3RaceMode::kCircuitRace, *mlp_provider, fm3_rcfg);
      }
    }
    skid_sys.clear();
    reset_rewind_all();
    if (win) {
      const std::string wt = "Shift Engine [" + badge + "] — " + track_label;
      SDL_SetWindowTitle(win, wt.c_str());
    }
    std::printf("[%s] hot-reload track -> %s (chunks=%zu tris=%zu laps=%u)\n", badge.c_str(), track_label.c_str(),
                gpu_host.world_chunk_count(), ntris, target_laps);
    return true;
  };

  const std::vector<std::string> hot_swap_tracks =
      is_fh2 ? std::vector<std::string>{"Nice", "Sisteron", "Montellino", "Castelletto", "SanGiovanni", "SaintMartin"}
             : (is_fm4 ? fm4_mod.discover_tracks(vfs)
                       : std::vector<std::string>{"LagunaSeca", "MapleValley", "LeMans", "Tsukuba", "FujimiKaido"});
  size_t hot_swap_track_idx = 0;
  for (size_t i = 0; i < hot_swap_tracks.size(); ++i) {
    if (lower_ascii(track_label).find(lower_ascii(hot_swap_tracks[i])) != std::string::npos) {
      hot_swap_track_idx = i;
      break;
    }
  }

  auto rebuild_player_vehicle_preserving_pose = [&]() {
    if (vehicles.empty()) return;
    const drive::Vec3 cur_pos = vehicles[0]->position();
    const drive::Quat cur_rot = vehicles[0]->orientation();
    const drive::Vec3 cur_fwd = drive::rotate(cur_rot, {0.0, 0.0, 1.0});
    const double cur_heading = std::atan2(cur_fwd.x, cur_fwd.z);
    const double cur_speed = vehicles[0]->speed();
    vehicles[0] = std::make_unique<drive::Vehicle>(base_params);
    vehicles[0]->set_assists(assists_cfg.to_vehicle_assists());
    if (!showroom_mode && std::fabs(cur_speed) > 1.0) {
      vehicles[0]->launch(cur_pos, cur_heading, cur_speed);
    } else {
      vehicles[0]->reset(drive::Vec3{cur_pos.x, cur_pos.y + 0.12, cur_pos.z}, cur_heading);
      vehicles[0]->settle_on_ground(*ground);
    }
    if (!consumables.empty()) {
      drive::init_consumables(consumables[0], base_params, tuning, 55.0);
    }
    if (!brains.empty() && brains[0]) {
      brains[0]->configure_for_vehicle(vehicles[0]->params());
    }
  };

  auto apply_swapped_car_physics = [&](bool apply_shell_upgrades) {
    populate_shell_upgrades_for_car(catalog.get(), car_stats.media_name, game_shell);
    WaveDVehicleBuildDetails pdet{};
    player_stock_params = build_vehicle_params_from_catalog_detailed(catalog.get(), vfs, car_stats.media_name, nullptr,
                                                                     nullptr, handling_policy.substep_hz, {}, &pdet);
    sync_tuning_defaults_from_car_params(player_stock_params, tuning);
    game_shell.set_tuning(tuning);
    const CarFittedUpgrades fitted = game_shell.fitted_upgrades();
    base_params = build_vehicle_params_from_catalog_detailed(
        catalog.get(), vfs, car_stats.media_name, apply_shell_upgrades ? &fitted : nullptr,
        (is_fh2 || is_fm3 || is_fm4) ? &tuning : nullptr, handling_policy.substep_hz, badge, &pdet);
    player_offroad_front_grip = pdet.offroad_front_grip;
    player_offroad_rear_grip = pdet.offroad_rear_grip;
    player_offroad_power = pdet.offroad_power;
    if (!car_half_extents.empty()) car_half_extents[0] = pdet.half_extents;
    if (!car_offroad_front_grip.empty()) car_offroad_front_grip[0] = pdet.offroad_front_grip;
    if (!car_offroad_rear_grip.empty()) car_offroad_rear_grip[0] = pdet.offroad_rear_grip;
    if (!car_offroad_power.empty()) car_offroad_power[0] = pdet.offroad_power;
    rebuild_player_vehicle_preserving_pose();
  };

  auto sync_assists_to_runtime = [&]() {
    if (!vehicles.empty()) {
      vehicles[0]->set_assists(assists_cfg.to_vehicle_assists());
    }
    if (assists_cfg.damage_mode != DamageMode::kSimulation) {
      const auto clean_dm = assists_cfg.to_damage_mods_baseline();
      for (auto& dm : car_sim_damage) dm = clean_dm;
      fh2_h2h_rival_sim_damage = clean_dm;
    }
    if (racing_line) {
      sync_race_director_and_brains(director, brains, assists_cfg.ai_difficulty, /*rubberbanding=*/true);
    }
  };

  auto build_live_audio_telemetry = [&](bool handbrake_override) -> audio::LiveAudioTelemetry {
    audio::LiveAudioTelemetry atel{};
    if (vehicles.empty()) return atel;
    atel.rpm = vehicles[0]->rpm();
    atel.redline_rpm = vehicles[0]->params().redline_rpm;
    atel.throttle = vehicles[0]->applied_throttle();
    if (autovista_active) {
      const float rev = autovista.engine_rev_rpm_norm();
      atel.rpm = 950.0 + double(rev) * std::max(1000.0, atel.redline_rpm - 1150.0);
      atel.throttle = double(rev);
    }
    atel.brake = vehicles[0]->shaped_input().brake;
    atel.speed_mps = std::fabs(vehicles[0]->speed());
    atel.collision_impulse = vehicles[0]->body_contact_force();
    atel.gear = vehicles[0]->gear();
    atel.surface = player_audio_surface;
    atel.handbrake = handbrake_override || vehicles[0]->shaped_input().handbrake;
    atel.active_aero = !field_fx.empty() ? field_fx[0].active_aero_deploy : 0.0f;
    double max_slip = 0.0;
    for (const auto& w : vehicles[0]->wheels()) {
      max_slip = std::max(max_slip, std::hypot(w.slip_ratio, w.slip_angle));
    }
    atel.slip_mag = std::min(2.5, max_slip);
    atel.offroad_surface_01 = std::clamp(player_offroad_intensity, 0.0f, 1.0f);
    if (is_fh2 && !showroom_mode) {
      compute_fh2_traffic_doppler(fh2_road_ai, vehicles[0]->position(), vehicles[0]->velocity(),
                                  atel.traffic_passby_01, atel.traffic_doppler_shift);
    }
    return atel;
  };

  auto hot_swap_player_car = [&](std::string_view media_name, bool apply_shell_upgrades) -> bool {
    if (media_name.empty()) return false;
    const std::string target_media(media_name);
    const std::array<float, 3> swap_paint =
        resolve_oem_paint_for_car(catalog.get(), target_media, mat_profile.default_hero_paint);
    LoadedCarStats new_stats{};
    size_t new_idx = player_asset_idx;
    std::string swap_err;
    const bool swapped =
        is_third_party
            ? gpu_host.upload_procedural_car(target_media, swap_paint, new_stats, new_idx, swap_err)
            : gpu_host.load_and_upload_car(vfs, *catalog, target_media, default_car, mat_profile, new_stats, new_idx,
                                           swap_err);
    if (!swapped) return false;
    car_stats = new_stats;
    active_car_label = resolve_car_label(car_stats.media_name);
    player_asset_idx = new_idx;
    if (!car_asset_indices.empty()) car_asset_indices[0] = player_asset_idx;
    if (!car_media_names.empty()) car_media_names[0] = car_stats.media_name;
    if (!car_paints.empty()) {
      car_paints[0] = resolve_oem_paint_for_car(catalog.get(), car_stats.media_name, mat_profile.default_hero_paint);
    }
    if (fh2_session) {
      (void)fh2_session->car_challenges().select_car_by_media(car_stats.media_name);
    }
    if (fm4_career) {
      fm4_career->set_active_car_media(car_stats.media_name);
      sync_fm4_shell_context();
    }
    apply_swapped_car_physics(apply_shell_upgrades);
    (void)load_engine_audio_for_car(car_stats.media_name, vehicles[0]->params().redline_rpm);
    return true;
  };

  auto start_fh2_bucket_list_live = [&](int bl_id) -> bool {
    if (!start_fh2_bucket_list_live_core(bl_id)) return false;
    if (const auto* bdef = fh2_session ? fh2_session->bucket_list().active_def() : nullptr) {
      if (!bdef->hero_car_media.empty() && vfs.exists("media/cars/" + lower_ascii(bdef->hero_car_media) + ".zip")) {
        (void)hot_swap_player_car(bdef->hero_car_media, /*apply_shell_upgrades=*/false);
      }
      board_toast_timer = 3.6f;
      board_toast_title = "BUCKET LIST #" + std::to_string(bdef->id) + " STARTED";
      board_toast_detail = bdef->name + "  -  HERO CAR: " + active_car_label;
    }
    return true;
  };

  auto handle_shell_result = [&](const ShellStepResult& sres) {
    if (sres.swap_car && !sres.selected_car_media.empty()) {
      (void)hot_swap_player_car(sres.selected_car_media, /*apply_shell_upgrades=*/true);
      if (is_fh2 && fh2_session) {
        int64_t cid = 0;
        if (const auto* ac = game_shell.active_car(); ac && ac->ordinal > 0) {
          cid = int64_t(ac->ordinal);
        } else if (catalog) {
          if (const auto* cc = catalog->find_car_by_media(sres.selected_car_media)) {
            cid = int64_t(cc->id);
          }
        }
        if (cid > 0) {
          int64_t existing_gid = 0;
          for (const auto& gc : fh2_session->garage().cars) {
            if (gc.car_id == cid) {
              existing_gid = gc.id;
              break;
            }
          }
          if (existing_gid > 0) {
            fh2_session->garage().selected = existing_gid;
          } else {
            const std::map<std::string, int64_t> stock;
            int64_t gid = 0;
            const double pi_norm = std::clamp(double(game_shell.active_car_pi()) / 999.0, 0.1, 1.0);
            (void)garage::award_prize_car(fh2_session->garage(), cid, pi_norm, 5, 0, stock, &gid, true);
          }
        }
      }
    }
    if (!sres.starter_car_media.empty() && is_fh2) {
      if (fh2_session) {
        size_t starter_idx = 0;
        const auto& opts = fh2_session->opening().starter_options();
        const std::string target_lo = lower_ascii(sres.starter_car_media);
        for (size_t i = 0; i < opts.size(); ++i) {
          if (lower_ascii(opts[i].media_name) == target_lo) {
            starter_idx = i;
            break;
          }
        }
        if (fh2_session->opening().is_completed()) {
          fh2_session->start_opening_sequence();
        }
        (void)fh2_session->select_starter_car(starter_idx);
      }
      (void)hot_swap_player_car(sres.starter_car_media, /*apply_shell_upgrades=*/false);
      fh2_intro_active = false;
      game_shell.close();
      board_toast_timer = 4.5f;
      board_toast_title = "STARTER CAR SELECTED - WELCOME TO HORIZON!";
      board_toast_detail = active_car_label + " ADDED TO YOUR HORIZON GARAGE";
      if (fh2_session) {
        populate_fh2_shell_career_events();
        sync_fh2_shell_and_map_state();
        if (!cfg.no_save) (void)fh2_session->save(nullptr);
      }
      std::printf("[FH2] starter car selected: %s (%s)\n", sres.starter_car_media.c_str(), active_car_label.c_str());
    }
    if (sres.claim_barn_find_idx >= 0 && fh2_session) {
      int64_t awarded_gid = 0;
      const auto* bdef = fh2_session->catalog().find_barn_find(sres.claim_barn_find_idx);
      if (fh2_session->collectibles().collect_barn(sres.claim_barn_find_idx, &fh2_session->garage(), &awarded_gid)) {
        std::string bname = bdef ? resolve_car_label(bdef->car_media) : std::string("BARN FIND CLASSIC");
        if (bdef && !bdef->car_media.empty() && vfs.exists("media/cars/" + lower_ascii(bdef->car_media) + ".zip")) {
          (void)hot_swap_player_car(bdef->car_media, /*apply_shell_upgrades=*/false);
        }
        board_toast_timer = 4.5f;
        board_toast_title = "BARN FIND COLLECTED - ADDED TO GARAGE!";
        board_toast_detail = bname;
        populate_fh2_shell_barn_finds();
        sync_fh2_shell_and_map_state();
        if (!cfg.no_save) (void)fh2_session->save(nullptr);
        std::printf("[FH2] barn-find claimed: #%d %s (gid=%lld)\n", sres.claim_barn_find_idx, bname.c_str(),
                    static_cast<long long>(awarded_gid));
      }
    }
    if (!sres.launch_fh2_mode.empty() && is_fh2 && fh2_session) {
      const std::string lmode = lower_ascii(sres.launch_fh2_mode);
      game_shell.close();
      ui4_host.set_screen(MultiGameUiScreen::kHud);
      if (lmode == "championship") {
        const int64_t cid = (sres.launch_fh2_id > 0) ? sres.launch_fh2_id : 1;
        board_toast_timer = 0.0f;
        if (start_fh2_championship_live(cid)) {
          reset_rewind_all();
          if (racing_line) {
            replay_dir.set_track_cameras(MultiGameReplayDirector::build_trackside_tv_cameras(*racing_line, 210.0f));
            replay_dir.set_lap_length(float(racing_line->lap_length_m()));
          }
          if (board_toast_timer <= 0.0f) {
            board_toast_timer = 3.8f;
            board_toast_title = "HORIZON CHAMPIONSHIP STARTED";
            board_toast_detail = fh2_session->championship().definition().name;
          }
        }
      } else if (lmode == "roadtrip") {
        const int hub_idx = (sres.launch_fh2_id >= 0) ? int(sres.launch_fh2_id) : 0;
        (void)start_fh2_road_trip_live(hub_idx);
      } else if (lmode == "bucketlist") {
        const int bl_id = (sres.launch_fh2_id > 0) ? int(sres.launch_fh2_id) : 1;
        (void)start_fh2_bucket_list_live(bl_id);
      } else if (lmode == "showcase") {
        const int sc_id = (sres.launch_fh2_id >= 0) ? int(sres.launch_fh2_id) : 1;
        if (!showcase_dir.start_showcase(sc_id, &festival_anchor, festival_anchor_heading)) {
          (void)showcase_dir.start_showcase(1, &festival_anchor, festival_anchor_heading);
        }
        sync_showcase_pgeo_model();
        fh2_intro_active = false;
        fh2_car_meet_active = false;
        fh2_car_meet_cars.clear();
        std::printf("[FH2] showcase launched from shell: id=%d ('%s', pgeo=%d)\n", sc_id,
                    showcase_dir.hud_banner().c_str(), gpu_host.has_showcase_pgeo_model() ? 1 : 0);
      } else if (lmode == "carmeet") {
        (void)enter_fh2_car_meet_live(active_fh2_hub_name());
        board_toast_timer = 3.6f;
        board_toast_title = "ENTERED HORIZON CAR MEET";
        board_toast_detail = active_fh2_hub_name() + "  -  PRESS [X] FOR HALF-MILE SHOWDOWN";
      } else if (lmode == "fnf") {
        fh2_fnf_active = true;
        fh2_fnf_event_idx = (sres.launch_fh2_id >= 0) ? int(sres.launch_fh2_id) : 0;
        if (!fh2_session->fnf_events().empty()) {
          const size_t fi = size_t(std::clamp(fh2_fnf_event_idx, 0, int(fh2_session->fnf_events().size()) - 1));
          const auto& fev = fh2_session->fnf_events()[fi];
          if (!fev.hero_car_media.empty() && vfs.exists("media/cars/" + lower_ascii(fev.hero_car_media) + ".zip")) {
            (void)hot_swap_player_car(fev.hero_car_media, /*apply_shell_upgrades=*/false);
          }
        }
        setup_fh2_fnf_finish_waypoint();
      }
      sync_fh2_shell_and_map_state();
    }
    if (sres.launch_autovista) {
      game_shell.close();
      autovista_active = true;
      autovista.reset(cfg.autovista_hotspot);
      if (!is_third_party) {
        LoadedCarStats slod_stats{};
        size_t slod_idx = player_asset_idx;
        std::string slod_err;
        if (gpu_host.load_and_upload_car(vfs, *catalog, car_stats.media_name, default_car, mat_profile, slod_stats,
                                         slod_idx, slod_err, /*prefer_slod=*/true)) {
          car_stats = slod_stats;
          active_car_label = resolve_car_label(car_stats.media_name);
          player_asset_idx = slod_idx;
          if (!car_asset_indices.empty()) car_asset_indices[0] = player_asset_idx;
        }
      }
      std::printf("[%s] autovista: launched from shell (slod=%d)\n", badge.c_str(), car_stats.is_slod ? 1 : 0);
    }
    if (sres.apply_tuning || sres.dirty_physics_rebuild || game_shell.consume_dirty_physics_rebuild()) {
      tuning = game_shell.tuning();
      const CarFittedUpgrades fitted = game_shell.fitted_upgrades();
      WaveDVehicleBuildDetails pdet{};
      base_params = build_vehicle_params_from_catalog_detailed(catalog.get(), vfs, car_stats.media_name, &fitted,
                                                               &tuning, handling_policy.substep_hz, badge, &pdet);
      player_offroad_front_grip = pdet.offroad_front_grip;
      player_offroad_rear_grip = pdet.offroad_rear_grip;
      player_offroad_power = pdet.offroad_power;
      if (!car_half_extents.empty()) car_half_extents[0] = pdet.half_extents;
      if (!car_offroad_front_grip.empty()) car_offroad_front_grip[0] = pdet.offroad_front_grip;
      if (!car_offroad_rear_grip.empty()) car_offroad_rear_grip[0] = pdet.offroad_rear_grip;
      if (!car_offroad_power.empty()) car_offroad_power[0] = pdet.offroad_power;
      rebuild_player_vehicle_preserving_pose();
    }
    if (sres.assists_changed) {
      assists_cfg = game_shell.assists();
      sync_assists_to_runtime();
    }
    if (sres.apply_custom_livery) {
      cars::LiveryCompositor comp;
      cars::LiveryCanvas canvas;
      std::string lerr;
      if (comp.composite(game_shell.livery_document(), 1024u, canvas, /*apply_seam_bleed=*/true,
                         /*full_uv_mode=*/true)) {
        if (gpu_host.set_car_livery_rgba(player_asset_idx, canvas.rgba, canvas.width, canvas.height, lerr)) {
          car_paints[0] = game_shell.livery_document().base_paint_rgb;
        }
      }
    }
    if (sres.save_livery_file && !cfg.no_save) {
      std::error_code ec;
      const fs::path ldir = base_state_root / "liveries";
      fs::create_directories(ldir, ec);
      const fs::path lpath = ldir / (lower_ascii(car_stats.media_name) + ".shiftlivery");
      std::ofstream outf(lpath, std::ios::binary | std::ios::trunc);
      if (outf) {
        const std::string txt = game_shell.export_livery_text();
        outf.write(txt.data(), std::streamsize(txt.size()));
      }
    }
    if (sres.load_livery_file) {
      const fs::path lpath = base_state_root / "liveries" / (lower_ascii(car_stats.media_name) + ".shiftlivery");
      std::ifstream inf(lpath, std::ios::binary);
      if (inf) {
        std::string txt((std::istreambuf_iterator<char>(inf)), std::istreambuf_iterator<char>());
        if (game_shell.import_livery_text(txt)) {
          cars::LiveryCompositor comp;
          cars::LiveryCanvas canvas;
          std::string lerr;
          if (comp.composite(game_shell.livery_document(), 1024u, canvas, /*apply_seam_bleed=*/true,
                             /*full_uv_mode=*/true)) {
            if (gpu_host.set_car_livery_rgba(player_asset_idx, canvas.rgba, canvas.width, canvas.height, lerr)) {
              car_paints[0] = game_shell.livery_document().base_paint_rgb;
            }
          }
        }
      }
    }
    if (sres.apply_livery) {
      if (sres.selected_livery == "none" || sres.selected_livery.empty()) {
        gpu_host.clear_car_livery(player_asset_idx);
        if (!car_paints.empty()) {
          car_paints[0] = resolve_oem_paint_for_car(catalog.get(), car_stats.media_name, mat_profile.default_hero_paint);
        }
      } else {
        const auto ldoc = cars::LiveryCompositor::make_preset_livery(sres.selected_livery);
        cars::LiveryCompositor comp;
        cars::LiveryCanvas canvas;
        std::string lerr;
        if (comp.composite(ldoc, 1024u, canvas, /*apply_seam_bleed=*/true, /*full_uv_mode=*/true)) {
          if (gpu_host.set_car_livery_rgba(player_asset_idx, canvas.rgba, canvas.width, canvas.height, lerr)) {
            car_paints[0] = ldoc.base_paint_rgb;
          }
        }
      }
    }
    if (sres.switch_hub_or_track && !sres.selected_world_or_hub.empty()) {
      const auto* ev = game_shell.selected_event();
      const uint32_t laps = ev ? ev->laps : 3u;
      (void)reload_world_or_hub(sres.selected_world_or_hub, laps);
    }
    if (sres.start_race) {
      assists_cfg = game_shell.assists();
      sync_assists_to_runtime();
      const auto* ev = game_shell.selected_event();
      const std::string ev_title = ev ? ev->title : (track_label + " Grand Prix");
      const uint32_t ev_laps = ev ? std::max<uint32_t>(1u, ev->laps) : 3u;
      const uint64_t ev_cr = ev ? ev->reward_cr : 18500u;
      const uint32_t ev_xp = ev ? ev->reward_xp : 1650u;
      if (racing_line && !showroom_mode) {
        race::RaceRulesConfig rcfg{};
        rcfg.mode = race::RaceModeKind::kCircuitRace;
        rcfg.total_laps = ev_laps;
        director.configure(*racing_line, rcfg, total_cars);
        configure_race_director_checkpoints(director, *racing_line, /*is_cross_country=*/false);
      }
      race_flow.start_race(ev_title, ev_laps, ev_cr, ev_xp, /*countdown=*/!showroom_mode);
      std::printf("[%s] race-start: '%s' (%u laps, base=%llu CR, countdown=3-2-1-GO)\n", badge.c_str(),
                  ev_title.c_str(), ev_laps, static_cast<unsigned long long>(ev_cr));
    }
    if (sres.unlock_fh2_perk_id >= 0 && fh2_session) {
      const bool unlocked = fh2_session->progression().unlock_perk(sres.unlock_fh2_perk_id);
      sync_fh2_shell_and_map_state();
      if (unlocked) {
        if (!cfg.no_save) (void)fh2_session->save(nullptr);
        std::printf("[FH2] perk unlocked: id=%d (sp=%d mask=0x%X)\n", sres.unlock_fh2_perk_id,
                    fh2_session->progression().skill_points(), fh2_session->progression().perks().unlocked_mask());
      } else {
        std::printf("[FH2] perk unlock declined: id=%d (sp=%d mask=0x%X)\n", sres.unlock_fh2_perk_id,
                    fh2_session->progression().skill_points(), fh2_session->progression().perks().unlocked_mask());
      }
    }
    if (sres.spin_fh2_wheelspin && fh2_session) {
      shift::games::fh2::Fh2WheelspinPrize prize{};
      if (fh2_session->progression().spin_wheelspin(prize)) {
        if (prize.kind == shift::games::fh2::Fh2WheelspinPrize::Kind::kCar) {
          const std::map<std::string, int64_t> stock;
          int64_t gid = 0;
          (void)garage::award_prize_car(fh2_session->garage(), prize.car_id, 0.85, 5, 0, stock, &gid, true);
          sync_fh2_garage_ownership_to_shell();
        }
        sync_fh2_shell_and_map_state(prize.label);
        if (!cfg.no_save) (void)fh2_session->save(nullptr);
        std::printf("[FH2] wheelspin won: %s (cr=%lld spins_left=%d)\n", prize.label.c_str(),
                    static_cast<long long>(fh2_session->progression().credits()),
                    fh2_session->progression().pending_wheelspins());
      } else {
        sync_fh2_shell_and_map_state("NO WHEELSPINS AVAILABLE");
      }
    }
    if (sres.open_fh2_world_map && is_fh2) {
      game_shell.close();
      sync_fh2_shell_and_map_state();
      sync_fh2_map_selection_to_hub(active_fh2_hub_name());
      ui4_host.set_screen(MultiGameUiScreen::kMapOrSeason);
      std::printf("[FH2] world-map: opened from shell (hub=%s)\n", active_fh2_hub_name().c_str());
    }
    if (sres.open_fh2_showroom && is_fh2) {
      game_shell.close();
      ui4_host.set_screen(MultiGameUiScreen::kHud);
      if (!showroom_mode) {
        cam_rig.set_mode(DriveCameraMode::kOrbit);
      }
      std::printf("[FH2] showroom: launched from shell\n");
    }
    if (sres.restart_race) {
      game_shell.close();
      ui4_host.set_screen(MultiGameUiScreen::kHud);
      assists_cfg = game_shell.assists();
      sync_assists_to_runtime();
      if (is_fh2 && fh2_session && fh2_champ_next_stage_ready && launch_fh2_next_championship_stage()) {
        reset_rewind_all();
        const auto& ch = fh2_session->championship();
        const std::string stg_title = ch.current_stage() ? ch.current_stage()->name : ch.definition().name;
        const uint32_t stg_laps = (racing_line && racing_line->is_closed_circuit()) ? 3u : 1u;
        race_flow.start_race(stg_title, stg_laps, 15000u, 2500u, /*countdown=*/!showroom_mode);
      } else {
        const auto* ev = game_shell.selected_event();
        const std::string ev_title = ev ? ev->title : (track_label + " Grand Prix");
        const uint32_t ev_laps = ev ? std::max<uint32_t>(1u, ev->laps) : 3u;
        const uint64_t ev_cr = ev ? ev->reward_cr : 18500u;
        const uint32_t ev_xp = ev ? ev->reward_xp : 1650u;
        if (racing_line && !showroom_mode) {
          race::RaceRulesConfig rcfg{};
          rcfg.mode =
              racing_line->is_closed_circuit() ? race::RaceModeKind::kCircuitRace : race::RaceModeKind::kPointToPoint;
          rcfg.total_laps = ev_laps;
          director.configure(*racing_line, rcfg, total_cars);
          configure_race_director_checkpoints(director, *racing_line, /*is_cross_country=*/false);
          const auto rgrid = director.build_starting_grid(total_cars, 7.5, 2.1);
          for (size_t gi = 0; gi < total_cars && gi < rgrid.size(); ++gi) {
            double gy = rgrid[gi].y;
            double hit_y = 0.0;
            if (backend->collision().sample_height(rgrid[gi].x, rgrid[gi].z, hit_y)) gy = hit_y;
            vehicles[gi]->reset(drive::Vec3{rgrid[gi].x, gy + 0.18, rgrid[gi].z}, rgrid[gi].heading_rad);
            vehicles[gi]->settle_on_ground(*ground);
            drive::init_consumables(consumables[gi], vehicles[gi]->params(), tuning, 55.0);
            pit_ctrls[gi] = drive::PitStopController{};
          }
          skid_sys.clear();
          reset_rewind_all();
          prev_player_lap = 1u;
          prev_player_lap_s = 0.0;
          player_last_lap_s = 0.0;
        }
        race_flow.start_race(ev_title, ev_laps, ev_cr, ev_xp, /*countdown=*/!showroom_mode);
        std::printf("[%s] race-restart: '%s' (%u laps)\n", badge.c_str(), ev_title.c_str(), ev_laps);
      }
    }
    if (sres.open_photo_mode) {
      game_shell.close();
      ui4_host.set_screen(MultiGameUiScreen::kHud);
      if (!photo_mode.active() && !vehicles.empty()) {
        const drive::Vec3 p = vehicles[0]->position();
        const drive::Vec3 fwd = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
        photo_mode.set_ground_floor_y(float(p.y));
        photo_mode.enter({float(p.x), float(p.y), float(p.z)}, float(std::atan2(fwd.x, fwd.z)));
      }
      std::printf("[%s] photo-mode: opened from shell\n", badge.c_str());
    }
    if (sres.open_controls) {
      game_shell.close();
      controls_return_to_shell = true;
      ui4_host.set_screen(MultiGameUiScreen::kControls);
      std::printf("[%s] controls: opened from shell\n", badge.c_str());
    }
    if (sres.save_requested && !cfg.no_save) {
      if (fh2_session) {
        // Mirror only actual shell purchases (debit delta) into Fh2OpenWorldSession without overwriting real credits.
        if (!sres.spin_fh2_wheelspin && sres.unlock_fh2_perk_id < 0 && game_shell.credits() < last_fh2_shell_credits) {
          const uint64_t spent_delta = last_fh2_shell_credits - game_shell.credits();
          (void)fh2_session->progression().spend_credits(int64_t(spent_delta));
        }
        last_fh2_shell_credits = game_shell.credits();
        (void)fh2_session->save(nullptr);
      }
      if (fm3_session) {
        fm3_session->mutable_progression().set_credits(int64_t(game_shell.credits()));
        (void)fm3_session->save(nullptr);
      }
      if (fm4_career && !fm4_save_path.empty()) {
        fm4_career->set_credits(int64_t(game_shell.credits()));
        (void)fm4_career->save(fm4_save_path, nullptr);
        sync_fm4_shell_context();
      }
    }
  };

  // Interactive Vulkan/DX12 GPU window loop.
  if (!cfg.headless) {
    MultiGameInputHost input_host;
    input_host.init();
    input_host.set_steering_mode(int(assists_cfg.steering_mode));
    if (input_host.has_gamepad()) {
      std::printf("[%s] input: gamepad connected (%s)\n", badge.c_str(), input_host.gamepad_name().c_str());
    }
    bool running = true;
    uint32_t frames = 0;
    uint32_t photo_seq = 0;
    int prev_gear = vehicles[0]->gear();
    auto prev_clock = std::chrono::steady_clock::now();
    double sim_accum = 0.0;
    float elapsed_sec = 0.0f;
    std::vector<ui::HitZone> last_ui_hits;
    float fh2_map_stick_x = 0.0f;
    float fh2_map_stick_y = 0.0f;
    int fh2_map_waypoint_hub_idx = -1;
    last_radio_label = audio_host.now_playing_label();
    auto trigger_radio_toast = [&](std::string_view label) {
      if (label.empty()) return;
      std::string station(label);
      std::string track;
      size_t sep = label.find(" - ");
      size_t sep_len = 3u;
      if (sep == std::string_view::npos) {
        sep = label.find(" | ");
        sep_len = 3u;
      }
      if (sep == std::string_view::npos) {
        sep = label.find(": ");
        sep_len = 2u;
      }
      if (sep != std::string_view::npos) {
        station = std::string(label.substr(0, sep));
        track = std::string(label.substr(sep + sep_len));
      }
      radio_toast_station = std::move(station);
      radio_toast_track = std::move(track);
      radio_toast_timer = 3.5f;
    };
    auto fast_travel_fh2_to_world_pos = [&](double wx, double wz, std::string_view label, bool is_hub) -> bool {
      if (!is_fh2 || is_third_party || !fh2_session || vehicles.empty()) return false;
      if (!fh2_session->can_fast_travel(is_hub)) {
        fast_travel_banner_timer = 3.2f;
        fast_travel_banner_title = "FAST TRAVEL ANYWHERE LOCKED";
        fast_travel_banner_detail = "UNLOCK THE 'FAST TRAVEL ANYWHERE' PERK TO TRAVEL OFF-HUB";
        return false;
      }

      double tx = wx;
      double ty = 0.0;
      double tz = wz;
      double thead = 0.0;
      if (fh2_session->navigation().ready() && !fh2_session->navigation().roads().roads().empty()) {
        const auto& roads = fh2_session->navigation().roads();
        const auto hit = roads.nearest(wx, wz, /*drivable_only=*/false, /*max_dist=*/2500.0);
        if (hit.road >= 0) {
          std::array<double, 2> tan{0.0, 1.0};
          const traffic::P3 pt = roads.point_at(hit.road, hit.s, nullptr, &tan);
          tx = pt.x;
          ty = pt.y;
          tz = pt.z;
          thead = std::atan2(tan[0], tan[1]);
        }
      }

      const auto hs_before = fh2_session->hud_summary();
      const int64_t cost_cr = fh2_session->fast_travel_cost_cr();
      const bool is_free = (cost_cr <= 0) || (hs_before.fast_travel_boards_smashed >= 50);
      std::string ft_err;
      if (!fh2_session->fast_travel_to({tx, ty, tz}, is_hub, &ft_err)) {
        fast_travel_banner_timer = 3.0f;
        fast_travel_banner_title = "FAST TRAVEL UNAVAILABLE";
        fast_travel_banner_detail = "NEED " + format_comma_int(int(cost_cr)) + " CR (HAVE " +
                                    format_comma_int(int(fh2_session->progression().credits())) + " CR)";
        return false;
      }

      auto ow = std::make_unique<world::OpenWorldBackend>();
      auto manifest = fh2_mod.default_world_manifest();
      manifest.default_spawn = {float(tx), float(ty), float(tz)};
      manifest.default_heading_rad = float(thead);
      std::string rerr;
      if (!ow->open_from_vfs(vfs, manifest, tx, tz, 500.0, &rerr)) {
        if (!is_free && cost_cr > 0) fh2_session->progression().add_credits(cost_cr, false);
        return false;
      }

      renderer.wait_idle();
      world::AnimatedWorldSystem::clear_last_ground(nullptr);
      backend = std::move(ow);
      uploaded_world_gen = backend->visual_generation();
      ground = backend->collision().ground() ? backend->collision().ground() : &fallback_ground;
      if (anim_world_loaded) {
        anim_world.invalidate_spectator_ground_cache();
        anim_world.invalidate_grass_ground_cache();
      }
      if (smash_world_loaded) smash_world.clear_debris();
      if (showcase_dir.active()) {
        showcase_dir.reset();
        gpu_host.clear_showcase_pgeo_model();
      }
      size_t ntris = 0, ntex = 0;
      (void)gpu_host.upload_world(*backend, mat_profile, nullptr, vfs, ntris, ntex, rerr);

      double gy = ty;
      (void)backend->collision().sample_height(tx, tz, gy);
      vehicles[0]->reset(drive::Vec3{tx, gy + 0.18, tz}, thead);
      vehicles[0]->settle_on_ground(*ground);

      auto nav_ground_cb = [b = backend.get()](double x, double z, double /*y_hint*/, double& out_y) -> bool {
        return b->collision().sample_height(x, z, out_y);
      };
      if (auto* pop = fh2_session->navigation().traffic_population()) pop->set_ground(nav_ground_cb);
      if (auto* driv = fh2_session->navigation().drivatars()) driv->set_ground(nav_ground_cb);

      const drive::Vec3 p0 = vehicles[0]->position();
      const drive::Vec3 f0 = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
      const double h0 = std::atan2(f0.x, f0.z);
      const traffic::Roads* roads_ptr =
          fh2_session->navigation().ready() ? &fh2_session->navigation().roads() : nullptr;
      fh2_road_ai.populate_initial(roads_ptr, backend->collision(), p0, h0);
      populate_fh2_speed_traps();
      board_debris.clear();
      sync_fh2_ocean_and_post_zone(/*log_startup=*/false);
      fh2_skill_chain.reset_chain();
      fh2_car_meet_active = false;
      fh2_car_meet_cars.clear();
      fh2_h2h.cancel();
      fh2_showdown.active = false;
      fh2_session->leave_car_meet();
      fh2_map_waypoint_active = false;
      fh2_map_waypoint_hub_idx = -1;
      fh2_session->navigation().clear_gps();
      skid_sys.clear();
      reset_rewind_all();
      zone_blender.initialized = false;
      have_uploaded_fh2_lut = false;

      ui4_host.set_screen(MultiGameUiScreen::kHud);
      fast_travel_banner_timer = 3.8f;
      fast_travel_banner_title = "FAST TRAVELED TO " + upper_ascii(label);
      fast_travel_banner_detail = is_free ? "FREE FAST TRAVEL" : ("-" + format_comma_int(int(cost_cr)) + " CR");
      sync_fh2_shell_and_map_state();
      if (!cfg.no_save) (void)fh2_session->save(nullptr);
      std::printf("[FH2] fast-travel-anywhere -> (%.1f, %.1f) '%.*s' (%s)\n", tx, tz, int(label.size()), label.data(),
                  fast_travel_banner_detail.c_str());
      return true;
    };

    auto try_fh2_map_fast_travel = [&]() {
      if (!is_fh2) return;
      const auto& ms = ui4_host.fh2_map_state();

      // If the player unlocked Fast Travel Anywhere and panned the map cursor off-center, snap to nearest road!
      if (fh2_session && fh2_session->can_fast_travel(/*is_hub=*/false) && std::hypot(ms.pan_u, ms.pan_v) > 0.02f) {
        const float zoom = std::clamp(ms.zoom, 1.0f, 2.6f);
        const float half_u = 0.5f / zoom;
        const float half_v = 0.5f / zoom;
        float hu = 0.5f, hv = 0.5f;
        const char* sel_hub = MultiGameUi4Host::fh2_map_hub_name(ms.selected_hub_idx);
        std::array<float, 3> hpos{};
        if (sel_hub && world::try_hub_spawn_for_name(sel_hub, hpos)) {
          (void)fh2_map_world_to_uv(double(hpos[0]), double(hpos[2]), hu, hv);
        }
        const float cu = std::clamp(0.5f + ms.pan_u + (zoom > 1.05f ? (hu - 0.5f) * 0.65f : 0.0f), half_u, 1.0f - half_u);
        const float cv = std::clamp(0.5f + ms.pan_v + (zoom > 1.05f ? (hv - 0.5f) * 0.65f : 0.0f), half_v, 1.0f - half_v);
        double wx = 0.0, wz = 0.0;
        if (fh2_map_uv_to_world(cu, cv, wx, wz)) {
          (void)fast_travel_fh2_to_world_pos(wx, wz, "SOUTHERN EUROPE ROAD", /*is_hub=*/false);
          return;
        }
      }

      const char* hub_cstr = MultiGameUi4Host::fh2_map_hub_name(ms.selected_hub_idx);
      if (!hub_cstr || hub_cstr[0] == '\0') return;
      const std::string target_hub(hub_cstr);

      bool is_free = ms.fast_travel_free;
      int64_t cost_cr = ms.fast_travel_cost_cr;
      if (fh2_session) {
        const auto hs = fh2_session->hud_summary();
        cost_cr = fh2_session->fast_travel_cost_cr();
        is_free = (cost_cr <= 0) || (hs.fast_travel_boards_smashed >= 50);
        if (is_free) cost_cr = 0;
        if (!is_free) {
          if (!fh2_session->progression().spend_credits(cost_cr)) {
            fast_travel_banner_timer = 3.0f;
            fast_travel_banner_title = "FAST TRAVEL UNAVAILABLE";
            fast_travel_banner_detail = "NEED " + format_comma_int(int(cost_cr)) + " CR (HAVE " +
                                        format_comma_int(int(fh2_session->progression().credits())) + " CR)";
            std::printf("[FH2] fast-travel to '%s' blocked: need %lld CR (have %lld CR)\n", target_hub.c_str(),
                        static_cast<long long>(cost_cr), static_cast<long long>(fh2_session->progression().credits()));
            return;
          }
        }
      }

      if (reload_world_or_hub(target_hub, 1u)) {
        ui4_host.set_screen(MultiGameUiScreen::kHud);
        fh2_map_waypoint_active = false;
        fh2_map_waypoint_hub_idx = -1;
        if (fh2_session) fh2_session->navigation().clear_gps();
        std::string upper_hub = target_hub;
        for (char& ch : upper_hub) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        fast_travel_banner_timer = 3.8f;
        fast_travel_banner_title = "FAST TRAVELED TO " + upper_hub;
        fast_travel_banner_detail = is_free ? "FREE FAST TRAVEL" : ("-" + format_comma_int(int(cost_cr)) + " CR");
        if (fh2_session) {
          sync_fh2_shell_and_map_state();
          if (!cfg.no_save) (void)fh2_session->save(nullptr);
        }
        std::printf("[FH2] fast-travel -> %s (%s)\n", target_hub.c_str(), fast_travel_banner_detail.c_str());
      } else if (fh2_session && !is_free && cost_cr > 0) {
        fh2_session->progression().add_credits(cost_cr, false);
      }
    };
    auto sync_fh2_map_waypoint_from_selection = [&]() {
      if (!is_fh2 || vehicles.empty()) return;
      const int sel_idx = ui4_host.fh2_map_state().selected_hub_idx;
      const char* hub_cstr = MultiGameUi4Host::fh2_map_hub_name(sel_idx);
      if (!hub_cstr || hub_cstr[0] == '\0') return;
      std::array<float, 3> hub_pos{};
      if (!world::try_hub_spawn_for_name(hub_cstr, hub_pos)) return;
      fh2_map_waypoint_active = true;
      fh2_map_waypoint_hub_idx = sel_idx;
      fh2_map_waypoint_pos = {double(hub_pos[0]), double(hub_pos[1]), double(hub_pos[2])};
      if (fh2_session && fh2_session->navigation().ready()) {
        const drive::Vec3 vp = vehicles[0]->position();
        (void)fh2_session->navigation().set_gps_destination(
            double(hub_pos[0]), double(hub_pos[2]), traffic::GpsDestKind::kFestival, hub_cstr, vp.x, vp.z);
      }
    };
    auto toggle_fh2_map_waypoint_from_selection = [&]() {
      if (!is_fh2 || vehicles.empty()) return;
      const int sel_idx = ui4_host.fh2_map_state().selected_hub_idx;
      const char* hub_cstr = MultiGameUi4Host::fh2_map_hub_name(sel_idx);
      if (!hub_cstr || hub_cstr[0] == '\0') return;
      if (fh2_map_waypoint_active && fh2_map_waypoint_hub_idx == sel_idx) {
        fh2_map_waypoint_active = false;
        fh2_map_waypoint_hub_idx = -1;
        if (fh2_session) fh2_session->navigation().clear_gps();
        board_toast_timer = 2.8f;
        board_toast_title = "GPS WAYPOINT CLEARED";
        board_toast_detail = upper_ascii(hub_cstr);
      } else {
        sync_fh2_map_waypoint_from_selection();
        board_toast_timer = 3.2f;
        board_toast_title = "GPS ROUTE SET";
        board_toast_detail = "DESTINATION: " + upper_ascii(hub_cstr);
      }
    };

    while (running) {
      MultiGameControlActions actions{};
      bool post_race_restart_key = false;
      shift::games::fh2::Fh2FlowInput fh2_flow_in{};
      SDL_Event ev;
      while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_EVENT_WINDOW_FOCUS_GAINED) renderer.set_window_focused(true);
        if (ev.type == SDL_EVENT_WINDOW_FOCUS_LOST) renderer.set_window_focused(false);
        if (fh2_boot_flow.consume_sdl_event(ev, fh2_flow_in, running, ui4_host.active_screen())) continue;
        const bool overlay_open_ev = !game_shell.is_open() && ui4_host.active_screen() != MultiGameUiScreen::kHud;
        if (!game_shell.is_open() && ui4_host.active_screen() == MultiGameUiScreen::kTitle) {
          const bool dismiss_key =
              (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat &&
               (ev.key.key == SDLK_RETURN || ev.key.key == SDLK_KP_ENTER || ev.key.key == SDLK_SPACE));
          const bool dismiss_pad =
              (ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN &&
               (ev.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH || ev.gbutton.button == SDL_GAMEPAD_BUTTON_START));
          const bool dismiss_mouse =
              (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN && ev.button.which != SDL_TOUCH_MOUSEID &&
               ev.button.button == SDL_BUTTON_LEFT);
          if (dismiss_key || dismiss_pad || dismiss_mouse) {
            ui4_host.set_screen(MultiGameUiScreen::kHud);
            std::printf("[%s] ui4-screen -> %s (%s)\n", badge.c_str(),
                        multi_game_ui_screen_name(ui4_host.active_screen()),
                        ui4_host.active_scene_name().empty() ? "fallback" : ui4_host.active_scene_name().c_str());
            continue;
          }
        }
        if (!game_shell.is_open() && ui4_host.active_screen() == MultiGameUiScreen::kPostRace &&
            ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat && ev.key.scancode == SDL_SCANCODE_R) {
          post_race_restart_key = true;
          continue;
        }
        bool consumed_by_fh2_map = false;
        const bool fh2_map_active =
            is_fh2 && !game_shell.is_open() && ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason;
        if (fh2_map_active) {
          if (ev.type == SDL_EVENT_KEY_DOWN) {
            if (!ev.key.repeat && (ev.key.key == SDLK_LEFT || ev.key.key == SDLK_A)) {
              ui4_host.fh2_map_select_delta(-1);
              sync_fh2_map_waypoint_from_selection();
              consumed_by_fh2_map = true;
            } else if (!ev.key.repeat && (ev.key.key == SDLK_RIGHT || ev.key.key == SDLK_D)) {
              ui4_host.fh2_map_select_delta(+1);
              sync_fh2_map_waypoint_from_selection();
              consumed_by_fh2_map = true;
            } else if (ev.key.key == SDLK_UP || ev.key.key == SDLK_W) {
              ui4_host.fh2_map_pan_delta(0.0f, -0.05f);
              consumed_by_fh2_map = true;
            } else if (ev.key.key == SDLK_DOWN || ev.key.key == SDLK_S) {
              ui4_host.fh2_map_pan_delta(0.0f, +0.05f);
              consumed_by_fh2_map = true;
            } else if (ev.key.key == SDLK_EQUALS || ev.key.key == SDLK_KP_PLUS) {
              ui4_host.fh2_map_zoom_delta(+0.35f);
              consumed_by_fh2_map = true;
            } else if (ev.key.key == SDLK_MINUS || ev.key.key == SDLK_KP_MINUS) {
              ui4_host.fh2_map_zoom_delta(-0.35f);
              consumed_by_fh2_map = true;
            } else if (!ev.key.repeat && (ev.key.key == SDLK_TAB || ev.key.key == SDLK_F || ev.key.key == SDLK_Y)) {
              auto& ms = ui4_host.fh2_map_state();
              ms.filter_mode = (ms.filter_mode + 1) % 3;
              consumed_by_fh2_map = true;
            } else if (!ev.key.repeat && ev.key.key == SDLK_X) {
              toggle_fh2_map_waypoint_from_selection();
              consumed_by_fh2_map = true;
            } else if (!ev.key.repeat &&
                       (ev.key.key == SDLK_RETURN || ev.key.key == SDLK_KP_ENTER || ev.key.key == SDLK_SPACE)) {
              try_fh2_map_fast_travel();
              consumed_by_fh2_map = true;
            } else if (!ev.key.repeat && (ev.key.key == SDLK_ESCAPE || ev.key.key == SDLK_BACKSPACE)) {
              ui4_host.set_screen(MultiGameUiScreen::kHud);
              consumed_by_fh2_map = true;
            }
          } else if (ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
            switch (ev.gbutton.button) {
              case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
                ui4_host.fh2_map_select_delta(-1);
                sync_fh2_map_waypoint_from_selection();
                consumed_by_fh2_map = true;
                break;
              case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
                ui4_host.fh2_map_select_delta(+1);
                sync_fh2_map_waypoint_from_selection();
                consumed_by_fh2_map = true;
                break;
              case SDL_GAMEPAD_BUTTON_DPAD_UP:
                ui4_host.fh2_map_pan_delta(0.0f, -0.05f);
                consumed_by_fh2_map = true;
                break;
              case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
                ui4_host.fh2_map_pan_delta(0.0f, +0.05f);
                consumed_by_fh2_map = true;
                break;
              case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
                ui4_host.fh2_map_zoom_delta(+0.35f);
                consumed_by_fh2_map = true;
                break;
              case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
                ui4_host.fh2_map_zoom_delta(-0.35f);
                consumed_by_fh2_map = true;
                break;
              case SDL_GAMEPAD_BUTTON_SOUTH:
                try_fh2_map_fast_travel();
                consumed_by_fh2_map = true;
                break;
              case SDL_GAMEPAD_BUTTON_EAST:
                ui4_host.set_screen(MultiGameUiScreen::kHud);
                consumed_by_fh2_map = true;
                break;
              case SDL_GAMEPAD_BUTTON_WEST:
                toggle_fh2_map_waypoint_from_selection();
                consumed_by_fh2_map = true;
                break;
              case SDL_GAMEPAD_BUTTON_NORTH: {
                auto& ms = ui4_host.fh2_map_state();
                ms.filter_mode = (ms.filter_mode + 1) % 3;
                consumed_by_fh2_map = true;
                break;
              }
              default:
                break;
            }
          } else if (ev.type == SDL_EVENT_GAMEPAD_AXIS_MOTION) {
            const float v = std::clamp(float(ev.gaxis.value) / 32767.0f, -1.0f, 1.0f);
            const float shaped = (std::fabs(v) <= 0.20f) ? 0.0f : v;
            if (ev.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTX) {
              fh2_map_stick_x = shaped;
              consumed_by_fh2_map = true;
            } else if (ev.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY) {
              fh2_map_stick_y = shaped;
              consumed_by_fh2_map = true;
            }
          }
        } else {
          fh2_map_stick_x = 0.0f;
          fh2_map_stick_y = 0.0f;
        }
        if (consumed_by_fh2_map) {
          continue;
        }
        if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat) {
          if (ev.key.key == SDLK_F8) {
            autovista_active = !autovista_active;
            if (autovista_active) {
              game_shell.close();
              autovista.reset(cfg.autovista_hotspot);
            }
            std::printf("[%s] autovista: %s\n", badge.c_str(), autovista_active ? "ON" : "OFF");
          } else if (autovista_active && !game_shell.is_open()) {
            if (ev.key.key >= SDLK_1 && ev.key.key <= SDLK_5) {
              autovista.select_hotspot(int(ev.key.key - SDLK_1));
            } else if (ev.key.key == SDLK_TAB) {
              autovista.next_hotspot();
            } else if (ev.key.key == SDLK_O) {
              autovista.toggle_all_panels();
            } else if (ev.key.key == SDLK_SPACE || ev.key.key == SDLK_R) {
              autovista.trigger_engine_rev();
            } else if (ev.key.key == SDLK_LEFT) {
              autovista.add_orbit_delta(-0.18f, 0.0f, 0.0f);
            } else if (ev.key.key == SDLK_RIGHT) {
              autovista.add_orbit_delta(0.18f, 0.0f, 0.0f);
            } else if (ev.key.key == SDLK_UP) {
              autovista.add_orbit_delta(0.0f, 0.08f, 0.0f);
            } else if (ev.key.key == SDLK_DOWN) {
              autovista.add_orbit_delta(0.0f, -0.08f, 0.0f);
            }
          } else if (is_fh2 && !showroom_mode && !game_shell.is_open() && !overlay_open_ev && !photo_mode.active()) {
            if (ev.key.key == SDLK_H && !fh2_h2h.active() && fh2_session) {
              (void)start_fh2_h2h_live(assists_cfg.ai_difficulty);
            } else if ((ev.key.key == SDLK_RETURN || ev.key.key == SDLK_KP_ENTER) && fh2_champ_next_stage_ready &&
                       fh2_session && fh2_session->championship().is_active()) {
              if (launch_fh2_next_championship_stage()) {
                reset_rewind_all();
              }
            } else if ((ev.key.key == SDLK_RETURN || ev.key.key == SDLK_KP_ENTER) && fh2_intro_active && fh2_session &&
                       !fh2_session->opening().is_completed()) {
              populate_fh2_shell_starter_options();
              game_shell.open_starter_car_picker();
            }
          }
        }
        if (autovista_active && !game_shell.is_open() && ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
            ev.button.button == SDL_BUTTON_LEFT) {
          int cur_px_w = int(fb_w), cur_px_h = int(fb_h);
          SDL_GetWindowSizeInPixels(win, &cur_px_w, &cur_px_h);
          int cur_log_w = int(fb_w), cur_log_h = int(fb_h);
          SDL_GetWindowSize(win, &cur_log_w, &cur_log_h);
          const float sx = cur_log_w > 0 ? float(cur_px_w) / float(cur_log_w) : 1.0f;
          const float sy = cur_log_h > 0 ? float(cur_px_h) / float(cur_log_h) : 1.0f;
          (void)autovista.handle_pointer_click(ev.button.x * sx, ev.button.y * sy, uint32_t(std::max(1, cur_px_w)),
                                               uint32_t(std::max(1, cur_px_h)));
        }
        input_host.handle_event(ev, actions, game_shell.is_open() || overlay_open_ev);
      }
      input_host.set_steering_mode(int(assists_cfg.steering_mode));
      input_host.sample_continuous(std::fabs(vehicles[0]->speed()), actions);
      if (actions.quit) running = false;
      if (actions.cycle_telemetry) {
        int next_p = int(tel_page) + 1;
        if (next_p > 4) next_p = -1;
        tel_page = static_cast<TelemetryPage>(next_p);
      }
      if (actions.next_radio) audio_host.next_station();
      if (actions.prev_radio) audio_host.prev_station();
      {
        const std::string cur_radio = audio_host.now_playing_label();
        if (actions.next_radio || actions.prev_radio || (!cur_radio.empty() && cur_radio != last_radio_label)) {
          last_radio_label = cur_radio;
          if (is_fh2) trigger_radio_toast(cur_radio);
        }
      }
      if (actions.toggle_mute) audio_host.toggle_mute();
      if (actions.cycle_braking_line && !showroom_mode) {
        const uint8_t next_mode = (static_cast<uint8_t>(assists_cfg.suggested_line) + 1u) % 3u;
        assists_cfg.suggested_line = static_cast<SuggestedLineMode>(next_mode);
      }
      if (actions.request_pit && !showroom_mode && !pit_ctrls.empty() && !pit_in_spline.empty()) {
        pit_ctrls[0].request_pit_entry();
        std::printf("[%s] pit: entry requested\n", badge.c_str());
      }
      if (actions.toggle_photo_mode) {
        if (photo_mode.active()) {
          photo_mode.exit();
        } else {
          const drive::Vec3 p = vehicles[0]->position();
          const drive::Vec3 fwd = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
          photo_mode.set_ground_floor_y(float(p.y));
          photo_mode.enter({float(p.x), float(p.y), float(p.z)}, float(std::atan2(fwd.x, fwd.z)));
        }
      }
      if (actions.toggle_replay && !showroom_mode && !photo_mode.active()) {
        if (replay_dir.is_active()) {
          replay_dir.exit_replay();
        } else if (replay_dir.enter_replay()) {
          std::printf("[%s] replay: entered (%zu frames, %zu TV pods)\n", badge.c_str(), replay_dir.frame_count(),
                      replay_dir.track_cameras().size());
        }
      }
      if (actions.toggle_shell) {
        if (game_shell.is_open()) {
          game_shell.close();
        } else {
          ui4_host.set_screen(MultiGameUiScreen::kHud);
          game_shell.open(ShellScreen::kMainMenu);
        }
      }

      const bool overlay_open = !game_shell.is_open() && ui4_host.active_screen() != MultiGameUiScreen::kHud;
      if (is_fh2 && !showroom_mode && !game_shell.is_open() && !overlay_open && !photo_mode.active() &&
          actions.activate_or_h2h && fh2_session && !vehicles.empty()) {
        if (fh2_champ_next_stage_ready && fh2_session->championship().is_active()) {
          if (launch_fh2_next_championship_stage()) {
            reset_rewind_all();
          }
        } else if (fh2_car_meet_active) {
          (void)start_fh2_car_meet_showdown_live();
        } else if (!fh2_h2h.active() && !fh2_showdown.active && !showcase_dir.active() &&
                   !fh2_session->championship().is_active() && !fh2_session->bucket_list().is_active()) {
          const drive::Vec3 p0 = vehicles[0]->position();
          if (const auto* bl = find_fh2_nearby_bucket_list(p0.x, p0.z)) {
            (void)start_fh2_bucket_list_live(bl->id);
          } else {
            std::string hub_lbl;
            if (find_fh2_nearby_festival_or_hub(p0.x, p0.z, hub_lbl)) {
              ui4_host.set_screen(MultiGameUiScreen::kHud);
              game_shell.open(ShellScreen::kMainMenu);
            } else {
              bool near_drivatar = false;
              for (const auto& dr : fh2_road_ai.drivatars()) {
                if (!dr.active) continue;
                if (std::hypot(dr.position.x - p0.x, dr.position.z - p0.z) <= 120.0) {
                  near_drivatar = true;
                  break;
                }
              }
              if (near_drivatar) {
                (void)start_fh2_h2h_live(assists_cfg.ai_difficulty);
              }
            }
          }
        }
      }

      // Mouse-wheel zoom on FH2 World Map overlay.
      if (is_fh2 && !game_shell.is_open() && ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason &&
          std::fabs(actions.zoom_delta) > 1e-4f) {
        ui4_host.fh2_map_zoom_delta(-actions.zoom_delta * 0.55f);
      }

      int cur_win_w = int(fb_w), cur_win_h = int(fb_h);
      SDL_GetWindowSize(win, &cur_win_w, &cur_win_h);
      int cur_px_w = int(fb_w), cur_px_h = int(fb_h);
      SDL_GetWindowSizeInPixels(win, &cur_px_w, &cur_px_h);
      const float mouse_sx = cur_win_w > 0 ? float(cur_px_w) / float(cur_win_w) : 1.0f;
      const float mouse_sy = cur_win_h > 0 ? float(cur_px_h) / float(cur_win_h) : 1.0f;
      const float mx_px = actions.mouse_x * mouse_sx;
      const float my_px = actions.mouse_y * mouse_sy;

      auto dispatch_overlay_nav = [&](ShellNavInput nav) {
        const MultiGameUiScreen scr = ui4_host.active_screen();
        if (scr == MultiGameUiScreen::kPause) {
          if (nav == ShellNavInput::kBack) {
            ui4_host.set_screen(MultiGameUiScreen::kHud);
          } else if (is_fh2) {
            if (nav == ShellNavInput::kTabNext) {
              game_shell.set_fh2_pause_tab((game_shell.fh2_pause_tab() + 1) % 6);
            } else if (nav == ShellNavInput::kTabPrev) {
              game_shell.set_fh2_pause_tab((game_shell.fh2_pause_tab() + 5) % 6);
            } else if (nav == ShellNavInput::kUp || nav == ShellNavInput::kDown || nav == ShellNavInput::kLeft ||
                       nav == ShellNavInput::kRight) {
              game_shell.open(ShellScreen::kMainMenu);
              (void)game_shell.handle_input(nav);
              game_shell.close();
            } else if (nav == ShellNavInput::kConfirm) {
              game_shell.open(ShellScreen::kMainMenu);
              const ShellStepResult r = game_shell.handle_input(ShellNavInput::kConfirm);
              ui4_host.set_screen(MultiGameUiScreen::kHud);
              handle_shell_result(r);
            }
          }
        } else if (scr == MultiGameUiScreen::kControls) {
          if (nav == ShellNavInput::kBack) {
            ui4_host.set_screen(MultiGameUiScreen::kHud);
            if (controls_return_to_shell) {
              controls_return_to_shell = false;
              game_shell.open(ShellScreen::kMainMenu);
            }
          }
        } else if (scr == MultiGameUiScreen::kPreRace) {
          if (nav == ShellNavInput::kConfirm) {
            ui4_host.set_screen(MultiGameUiScreen::kHud);
            ShellStepResult r{};
            r.start_race = true;
            handle_shell_result(r);
          } else if (nav == ShellNavInput::kBack) {
            ui4_host.set_screen(MultiGameUiScreen::kHud);
          }
        } else if (scr == MultiGameUiScreen::kPostRace) {
          if (nav == ShellNavInput::kConfirm) {
            game_shell.open(ShellScreen::kPostRace);
            const ShellStepResult r = game_shell.handle_input(ShellNavInput::kConfirm);
            game_shell.close();
            ui4_host.set_screen(MultiGameUiScreen::kHud);
            handle_shell_result(r);
            if (is_fh2 && fh2_session && fh2_champ_next_stage_ready && launch_fh2_next_championship_stage()) {
              reset_rewind_all();
            }
          } else if (nav == ShellNavInput::kSecondary) {
            ShellStepResult r{};
            r.restart_race = true;
            handle_shell_result(r);
          } else if (nav == ShellNavInput::kBack) {
            ui4_host.set_screen(MultiGameUiScreen::kHud);
          }
        }
      };

      if (game_shell.is_open()) {
        if (actions.shell_nav != 0) {
          handle_shell_result(game_shell.handle_input(static_cast<ShellNavInput>(actions.shell_nav)));
        }
      } else if (overlay_open) {
        if (post_race_restart_key) {
          dispatch_overlay_nav(ShellNavInput::kSecondary);
        } else if (actions.shell_nav != 0) {
          dispatch_overlay_nav(static_cast<ShellNavInput>(actions.shell_nav));
        }
      }

      // Exact Anark UI4 mouse hit-testing (falls back to MultiGameShell::handle_pointer when no UI4 hit zones exist).
      if ((game_shell.is_open() || overlay_open) && (actions.mouse_moved || actions.mouse_clicked)) {
        if (is_fh2 && !last_ui_hits.empty()) {
          ui::HitZone hz{};
          if (ui::hit_test_zones(last_ui_hits, mx_px, my_px, hz)) {
            const bool clicked = actions.mouse_clicked;
            if (hz.group == ui::kHitTab) {
              if (clicked) {
                if (game_shell.is_open()) {
                  switch (game_shell.active_screen()) {
                    case ShellScreen::kMainMenu:
                      game_shell.set_fh2_pause_tab(hz.index);
                      break;
                    case ShellScreen::kGarage:
                      game_shell.set_garage_buy_mode(hz.index == 0);
                      break;
                    case ShellScreen::kUpgradeTuning:
                      game_shell.set_upgrade_tab(hz.index);
                      break;
                    case ShellScreen::kLiveryEditor:
                      game_shell.set_livery_tab(hz.index);
                      break;
                    default:
                      break;
                  }
                } else if (ui4_host.active_screen() == MultiGameUiScreen::kPause) {
                  game_shell.set_fh2_pause_tab(hz.index);
                }
              }
            } else if (hz.group == ui::kHitRow) {
              const size_t ridx = size_t(std::max(0, hz.index));
              if (game_shell.is_open()) {
                switch (game_shell.active_screen()) {
                  case ShellScreen::kMainMenu:
                    game_shell.set_main_cursor(ridx);
                    break;
                  case ShellScreen::kEventPicker:
                    game_shell.set_event_cursor(ridx);
                    break;
                  case ShellScreen::kGarage:
                    game_shell.set_garage_cursor(ridx);
                    break;
                  case ShellScreen::kUpgradeTuning:
                    if (game_shell.upgrade_tab() == 0) game_shell.set_upgrade_cursor(ridx);
                    else game_shell.set_tuning_cursor(ridx);
                    break;
                  case ShellScreen::kPerks:
                    game_shell.set_perk_cursor(ridx);
                    break;
                  case ShellScreen::kStarterCar:
                    game_shell.set_starter_cursor(ridx);
                    break;
                  case ShellScreen::kPreRace:
                    game_shell.set_prerace_cursor(ridx);
                    break;
                  default:
                    break;
                }
                if (clicked) {
                  handle_shell_result(game_shell.handle_input(ShellNavInput::kConfirm));
                }
              } else if (ui4_host.active_screen() == MultiGameUiScreen::kPause) {
                game_shell.set_main_cursor(ridx);
                if (clicked) dispatch_overlay_nav(ShellNavInput::kConfirm);
              }
            } else if (hz.group == ui::kHitConfirm) {
              if (clicked) {
                if (game_shell.is_open()) handle_shell_result(game_shell.handle_input(ShellNavInput::kConfirm));
                else dispatch_overlay_nav(ShellNavInput::kConfirm);
              }
            } else if (hz.group == ui::kHitCancel) {
              if (clicked) {
                if (game_shell.is_open()) handle_shell_result(game_shell.handle_input(ShellNavInput::kBack));
                else dispatch_overlay_nav(ShellNavInput::kBack);
              }
            } else if (hz.group == ui::kHitStepLeft || hz.group == ui::kHitStepRight) {
              if (clicked) {
                const ShellNavInput dir = (hz.group == ui::kHitStepLeft) ? ShellNavInput::kLeft : ShellNavInput::kRight;
                if (game_shell.is_open()) handle_shell_result(game_shell.handle_input(dir));
                else dispatch_overlay_nav(dir);
              }
            } else if (hz.group == kFh2HitFilter) {
              if (clicked) {
                if (game_shell.is_open()) {
                  if (game_shell.active_screen() == ShellScreen::kGarage) {
                    game_shell.cycle_garage_make_filter(+1);
                  } else {
                    handle_shell_result(game_shell.handle_input(ShellNavInput::kFilter));
                  }
                } else if (ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason) {
                  auto& ms = ui4_host.fh2_map_state();
                  ms.filter_mode = (ms.filter_mode + 1) % 3;
                }
              }
            } else if (hz.group == kFh2HitWheelspin) {
              if (clicked && game_shell.is_open()) {
                const ShellNavInput nav = (game_shell.active_screen() == ShellScreen::kWheelspin)
                                              ? ShellNavInput::kConfirm
                                              : ShellNavInput::kFilter;
                handle_shell_result(game_shell.handle_input(nav));
              }
            } else if (hz.group == kFh2HitMapHub) {
              if (!game_shell.is_open() && ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason) {
                ui4_host.fh2_map_state().selected_hub_idx = std::clamp(hz.index, 0, 5);
                if (clicked) {
                  try_fh2_map_fast_travel();
                } else {
                  sync_fh2_map_waypoint_from_selection();
                }
              }
            } else if (hz.group == kFh2HitHelpBtn) {
              if (clicked) {
                const ShellNavInput nav = (hz.index == 0)   ? ShellNavInput::kConfirm
                                          : (hz.index == 1) ? ShellNavInput::kBack
                                          : (hz.index == 2) ? ShellNavInput::kSecondary
                                                            : ShellNavInput::kFilter;
                if (game_shell.is_open()) {
                  handle_shell_result(game_shell.handle_input(nav));
                } else if (ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason) {
                  if (hz.index == 0) try_fh2_map_fast_travel();
                  else if (hz.index == 1) ui4_host.set_screen(MultiGameUiScreen::kHud);
                  else if (hz.index == 2) toggle_fh2_map_waypoint_from_selection();
                  else if (hz.index == 3) {
                    auto& ms = ui4_host.fh2_map_state();
                    ms.filter_mode = (ms.filter_mode + 1) % 3;
                  }
                } else {
                  dispatch_overlay_nav(nav);
                }
              }
            }
          } else if (actions.mouse_clicked && !game_shell.is_open() &&
                     ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason && fh2_session &&
                     fh2_session->can_fast_travel(/*is_hub=*/false) && cur_px_w > 0 && cur_px_h > 0) {
            // Fast Travel Anywhere: click any arbitrary map cursor spot and snap to nearest Anthem.nav road!
            const auto& ms = ui4_host.fh2_map_state();
            const float zoom = std::clamp(ms.zoom, 1.0f, 2.6f);
            const float half_u = 0.5f / zoom;
            const float half_v = 0.5f / zoom;
            float hu = 0.5f, hv = 0.5f;
            const char* sel_hub = MultiGameUi4Host::fh2_map_hub_name(ms.selected_hub_idx);
            std::array<float, 3> hpos{};
            if (sel_hub && world::try_hub_spawn_for_name(sel_hub, hpos)) {
              (void)fh2_map_world_to_uv(double(hpos[0]), double(hpos[2]), hu, hv);
            }
            const float cu =
                std::clamp(0.5f + ms.pan_u + (zoom > 1.05f ? (hu - 0.5f) * 0.65f : 0.0f), half_u, 1.0f - half_u);
            const float cv =
                std::clamp(0.5f + ms.pan_v + (zoom > 1.05f ? (hv - 0.5f) * 0.65f : 0.0f), half_v, 1.0f - half_v);
            const float vis_u0 = cu - half_u;
            const float vis_v0 = cv - half_v;
            const float nu = std::clamp(mx_px / float(cur_px_w), 0.0f, 1.0f);
            const float nv = std::clamp(my_px / float(cur_px_h), 0.0f, 1.0f);
            const float click_u = vis_u0 + nu * (2.0f * half_u);
            const float click_v = vis_v0 + nv * (2.0f * half_v);
            double wx = 0.0, wz = 0.0;
            if (fh2_map_uv_to_world(click_u, click_v, wx, wz)) {
              (void)fast_travel_fh2_to_world_pos(wx, wz, "SOUTHERN EUROPE ROAD", /*is_hub=*/false);
            }
          }
        } else if (game_shell.is_open()) {
          handle_shell_result(game_shell.handle_pointer(mx_px, my_px, uint32_t(std::max(1, cur_px_w)),
                                                        uint32_t(std::max(1, cur_px_h)), actions.mouse_clicked));
        }
      }

      if (!game_shell.is_open() && !overlay_open && actions.hot_swap_track_delta != 0 && !showroom_mode &&
          !hot_swap_tracks.empty()) {
        const size_t n = hot_swap_tracks.size();
        hot_swap_track_idx = (hot_swap_track_idx + n + size_t(actions.hot_swap_track_delta > 0 ? 1 : n - 1)) % n;
        (void)reload_world_or_hub(hot_swap_tracks[hot_swap_track_idx], 3u);
      }
      if (actions.toggle_pause && rewind_buf.is_rewinding_or_preview()) {
        actions.rewind_cancel = true;
        actions.toggle_pause = false;
      }
      if (actions.toggle_pause) {
        if (game_shell.is_open()) {
          handle_shell_result(game_shell.handle_input(ShellNavInput::kBack));
        } else if (ui4_host.active_screen() == MultiGameUiScreen::kControls) {
          dispatch_overlay_nav(ShellNavInput::kBack);
        } else if (ui4_host.active_screen() != MultiGameUiScreen::kHud) {
          ui4_host.set_screen(MultiGameUiScreen::kHud);
        } else if (is_fh2) {
          game_shell.open(ShellScreen::kMainMenu);
        } else {
          ui4_host.set_screen(MultiGameUiScreen::kPause);
        }
        std::printf("[%s] ui4-screen -> %s (%s)\n", badge.c_str(),
                    multi_game_ui_screen_name(ui4_host.active_screen()),
                    ui4_host.active_scene_name().empty() ? "fallback" : ui4_host.active_scene_name().c_str());
      }
      if (actions.toggle_map_season) {
        if (game_shell.is_open()) {
          game_shell.close();
        }
        const bool opening_map = (ui4_host.active_screen() != MultiGameUiScreen::kMapOrSeason);
        ui4_host.set_screen(opening_map ? MultiGameUiScreen::kMapOrSeason : MultiGameUiScreen::kHud);
        if (opening_map && is_fh2) {
          sync_fh2_shell_and_map_state();
          sync_fh2_map_selection_to_hub(active_fh2_hub_name());
        }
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
      const bool ui_blocking_camera = game_shell.is_open() || (ui4_host.active_screen() != MultiGameUiScreen::kHud);
      if (photo_mode.active()) {
        if (actions.photo_cycle_preset) photo_mode.cycle_preset(1);
        if (std::fabs(actions.orbit_yaw_delta) > 1e-4f || std::fabs(actions.orbit_pitch_delta) > 1e-4f) {
          photo_mode.orbit(actions.orbit_yaw_delta, actions.orbit_pitch_delta);
        }
        if (std::fabs(actions.zoom_delta) > 1e-4f) photo_mode.dolly(actions.zoom_delta);
        if (actions.drive_input.throttle > 0.1 || actions.drive_input.brake > 0.1 ||
            std::fabs(actions.drive_input.steer) > 0.1) {
          photo_mode.pan_local(float(actions.drive_input.steer) * 0.08f,
                               float(actions.drive_input.throttle - actions.drive_input.brake) * 0.08f, 0.0f);
        }
      } else if (!ui_blocking_camera && replay_dir.is_active()) {
        if (actions.cycle_camera) replay_dir.cycle_camera(1);
        if (std::fabs(actions.orbit_yaw_delta) > 1e-4f || std::fabs(actions.orbit_pitch_delta) > 1e-4f ||
            std::fabs(actions.zoom_delta) > 1e-4f) {
          replay_dir.add_orbit(actions.orbit_yaw_delta, actions.orbit_pitch_delta, actions.zoom_delta);
        }
      } else if (!ui_blocking_camera && showroom_mode) {
        if (actions.cycle_camera) showroom_cam.cycle_preset(1);
        if (std::fabs(actions.orbit_yaw_delta) > 1e-4f || std::fabs(actions.orbit_pitch_delta) > 1e-4f) {
          showroom_cam.drag_orbit(actions.orbit_yaw_delta, actions.orbit_pitch_delta);
        }
        if (std::fabs(actions.zoom_delta) > 1e-4f) showroom_cam.zoom(actions.zoom_delta);
      } else if (!ui_blocking_camera) {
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
        const std::array<float, 3> fallback_paint =
            is_third_party ? kGridPaints[current_car_swap_idx % kGridPaints.size()] : mat_profile.default_hero_paint;
        const std::array<float, 3> swap_paint =
            resolve_oem_paint_for_car(catalog.get(), swappable_cars[current_car_swap_idx], fallback_paint);
        LoadedCarStats new_stats{};
        size_t new_idx = player_asset_idx;
        std::string swap_err;
        const bool swapped =
            is_third_party
                ? gpu_host.upload_procedural_car(swappable_cars[current_car_swap_idx], swap_paint, new_stats,
                                                 new_idx, swap_err)
                : gpu_host.load_and_upload_car(vfs, *catalog, swappable_cars[current_car_swap_idx], default_car,
                                               mat_profile, new_stats, new_idx, swap_err);
        if (swapped) {
          car_stats = new_stats;
          active_car_label = resolve_car_label(car_stats.media_name);
          player_asset_idx = new_idx;
          if (!car_asset_indices.empty()) car_asset_indices[0] = player_asset_idx;
          if (!car_media_names.empty()) car_media_names[0] = car_stats.media_name;
          if (!car_paints.empty()) {
            car_paints[0] = resolve_oem_paint_for_car(catalog.get(), car_stats.media_name, fallback_paint);
          }
          if (fh2_session) {
            (void)fh2_session->car_challenges().select_car_by_media(car_stats.media_name);
          }
          apply_swapped_car_physics(/*apply_shell_upgrades=*/false);
          (void)load_engine_audio_for_car(car_stats.media_name, vehicles[0]->params().redline_rpm);
          std::printf("[%s] hot-swap car -> %s (paint=(%.2f,%.2f,%.2f) real_xma_engine=%d bank=%s)\n", badge.c_str(),
                      car_stats.media_name.c_str(), car_paints[0][0], car_paints[0][1], car_paints[0][2],
                      audio_host.using_real_xma_engine() ? 1 : 0,
                      audio_host.active_engine_bank_name().empty() ? "-" : audio_host.active_engine_bank_name().c_str());
        }
      }

      const auto now_clock = std::chrono::steady_clock::now();
      const double dt = std::clamp(std::chrono::duration<double>(now_clock - prev_clock).count(), 0.0, 0.05);
      prev_clock = now_clock;
      elapsed_sec += float(dt);
      if (radio_toast_timer > 0.0f) {
        radio_toast_timer = std::max(0.0f, radio_toast_timer - float(dt));
      }
      if (is_fh2 && !game_shell.is_open() && ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason &&
          (std::fabs(fh2_map_stick_x) > 1e-3f || std::fabs(fh2_map_stick_y) > 1e-3f)) {
        ui4_host.fh2_map_pan_delta(fh2_map_stick_x * float(dt) * 0.55f, fh2_map_stick_y * float(dt) * 0.55f);
      }
      const bool sim_paused = (ui4_host.active_screen() == MultiGameUiScreen::kPause) ||
                              (ui4_host.active_screen() == MultiGameUiScreen::kControls) ||
                              (ui4_host.active_screen() == MultiGameUiScreen::kPreRace) ||
                              (ui4_host.active_screen() == MultiGameUiScreen::kPostRace) ||
                              (is_fh2 && ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason) ||
                              photo_mode.active() || game_shell.is_open();
      if (!sim_paused && has_tod && tod_clock.speed_scale > 0.0 && dt > 0.0) {
        tod_clock.advance(dt, tod_state.time_speed);
        tod_state = tod_system.evaluate(tod_clock);
        sky_sample = sky_model->evaluate(float(tod_clock.hour()));
        if (fh2_session) {
          fh2_session->navigation().set_hour(tod_clock.hour());
        }
      }
      if (showroom_mode) {
        if (!sim_paused) {
          showroom_cam.advance(float(dt));
          update_field_fx(float(dt));
        }
      } else if (replay_dir.is_active()) {
        if (!sim_paused) replay_dir.step(dt);
      } else if (!sim_paused) {
        if (assists_cfg.rewind_enabled && actions.rewind_trigger && rewind_buf.can_rewind()) {
          if (!rewind_buf.is_rewinding_or_preview()) {
            rewind_sidecar.capture_pre_rewind(capture_rewind_sidecar_now());
          }
          (void)rewind_buf.begin_rewind_step(MultiCarRewindBuffer::kDefaultStepBackS);
        }
        if (rewind_buf.is_rewinding_or_preview()) {
          auto vcopy = snapshot_vehicles_vec();
          RewindAuxSnapshot aux{};
          if (actions.rewind_confirm) {
            double resumed_t = vfx_time;
            (void)rewind_buf.confirm_resume(vcopy, consumables, pit_ctrls, resumed_t, &aux);
            restore_vehicles_vec(vcopy);
            vfx_time = resumed_t;
            restore_rewind_sidecar(rewind_sidecar.find_nearest(resumed_t));
            rewind_sidecar.truncate_after(resumed_t);
            sim_accum = 0.0;
          } else if (actions.rewind_cancel) {
            double restored_t = vfx_time;
            rewind_buf.cancel_rewind(vcopy, consumables, pit_ctrls, restored_t, &aux);
            restore_vehicles_vec(vcopy);
            vfx_time = restored_t;
            restore_rewind_sidecar(rewind_sidecar.pre_rewind());
            sim_accum = 0.0;
          } else {
            (void)rewind_buf.step_rewind_flow(dt, &vcopy, &consumables, &pit_ctrls, &aux);
            restore_vehicles_vec(vcopy);
            restore_rewind_sidecar(rewind_sidecar.find_nearest(rewind_buf.current_scrub_time_s()));
            update_field_fx(float(dt));
          }
        } else {
          sim_accum += dt;
          int steps_this_frame = 0;
          drive::Input effective_in = actions.drive_input;
          if (actions.clutch_hold) {
            effective_in.clutch = std::max(effective_in.clutch, 1.0);
          }
          if (is_fm4 || handling_policy.simulation_steering) {
            effective_in.steer = drive::shape_simulation_steering(
                effective_in.steer, vehicles[0]->speed(), vehicles[0]->angular_velocity().y,
                handling_policy.simulation_steering);
          }
          if (race_flow.controls_locked()) {
            effective_in.brake = 1.0;
            effective_in.handbrake = 1.0;
            effective_in.steer = 0.0;
          }
          while (sim_accum >= drive::Vehicle::kStep && steps_this_frame < 8) {
            step_field(true, effective_in);
            sim_accum -= drive::Vehicle::kStep;
            ++steps_this_frame;
          }
          if (race_flow.state() != RaceFlowState::kIdle) {
            const auto* rp0 = racing_line ? director.racer(0) : nullptr;
            const uint32_t cur_lap = rp0 ? rp0->lap : 1u;
            const bool fin = rp0 ? rp0->finished : false;
            const uint32_t cur_pos = rp0 ? rp0->position : 1u;
            const double best_s = (rp0 && rp0->best_lap_s > 1.0) ? rp0->best_lap_s
                                                                 : (rp0 ? std::max(1.0, rp0->current_lap_s) : 82.45);
            const bool clean = rp0 ? !rp0->dirty_lap : true;
            race_flow.step(dt, cur_lap, fin, cur_pos, uint32_t(total_cars), best_s, clean);
            if (race_flow.should_open_post_race()) {
              std::vector<std::string> rows;
              rows.push_back("1. PLAYER (" + active_car_label + ")");
              for (size_t ri = 1; ri < std::min<size_t>(total_cars, 4u); ++ri) {
                char rbuf[96];
                std::snprintf(rbuf, sizeof(rbuf), "%zu. RIVAL #%zu (+%.2fs)", ri + 1u, ri, 0.75 * double(ri));
                rows.push_back(rbuf);
              }
              const PostRaceSummary sum = race_flow.build_post_race_summary(
                  assists_cfg, game_shell.driver_level(), game_shell.driver_xp(), 2u, rows);
              const uint64_t total_award_cr = sum.base_cr + sum.assist_bonus_cr + sum.clean_bonus_cr;
              if (fm3_session) {
                fm3_session->mutable_progression().set_credits(
                    fm3_session->progression().credits() + int64_t(total_award_cr));
                (void)fm3_session->mutable_progression().add_driver_xp(int64_t(sum.xp_earned), fm3_session->catalog());
                if (!cfg.no_save) (void)fm3_session->save(nullptr);
              } else if (fh2_session) {
                if (fh2_fnf_active && !fh2_session->fnf_events().empty()) {
                  fh2_fnf_active = false;
                  fh2_fnf_has_finish = false;
                  (void)fh2_session->complete_fnf_event(fh2_fnf_event_idx);
                  sync_fh2_garage_ownership_to_shell();
                  populate_fh2_shell_career_events();
                } else if (!fh2_session->championship().is_active() && !fh2_champ_next_stage_ready) {
                  fh2_session->progression().add_credits(int64_t(total_award_cr), false);
                  (void)fh2_session->progression().add_xp(int(sum.xp_earned), false);
                }
                sync_fh2_shell_and_map_state();
                if (!cfg.no_save) (void)fh2_session->save(nullptr);
              } else if (fm4_career) {
                shift::games::fm4::Fm4RaceResultInput fm4_in{};
                fm4_in.event_id = track_label;
                fm4_in.finish_position = int(cur_pos);
                fm4_in.total_racers = int(total_cars);
                fm4_in.car_make = shift::games::fm4::Fm4CareerSession::infer_make_from_car_media(car_stats.media_name);
                fm4_in.base_cr_payout = int64_t(sum.base_cr);
                fm4_in.base_driver_xp = int64_t(sum.xp_earned);
                fm4_in.base_affinity_xp = 1600;
                fm4_in.difficulty_bonus_pct = difficulty_cr_bonus_pct(assists_cfg);
                fm4_in.clean_lap = clean;
                (void)fm4_career->record_world_tour_race_result(fm4_in);
                sync_fm4_shell_context();
                if (!cfg.no_save && !fm4_save_path.empty()) (void)fm4_career->save(fm4_save_path, nullptr);
              }
              game_shell.set_post_race(sum);
              game_shell.open(ShellScreen::kPostRace);
            }
          }
        }
      }

      if (autovista_active) {
        autovista.step(float(dt));
      }
      if (!vehicles.empty()) {
        const double cur_rpm = vehicles[0]->rpm();
        if (have_prev_player_rpm && dt > 1e-4) {
          player_rpm_rate = std::clamp((cur_rpm - prev_player_rpm) / dt, -30000.0, 30000.0);
        } else {
          player_rpm_rate = 0.0;
        }
        prev_player_rpm = cur_rpm;
        have_prev_player_rpm = true;
      }
      if (const auto* rp0 = racing_line ? director.racer(0) : nullptr) {
        if (rp0->lap > prev_player_lap) {
          if (prev_player_lap_s > 0.5) {
            player_last_lap_s = prev_player_lap_s;
          } else if (rp0->best_lap_s > 0.5) {
            player_last_lap_s = rp0->best_lap_s;
          }
          prev_player_lap = rp0->lap;
        }
        prev_player_lap_s = rp0->current_lap_s;
      }

      // Push live telemetry to the lock-free SDL3 real-time audio mixer.
      {
        const audio::LiveAudioTelemetry atel = build_live_audio_telemetry(actions.drive_input.handbrake);
        if (atel.gear != prev_gear) {
          audio_host.mixer().trigger_gearshift_pop();
          prev_gear = atel.gear;
        }
        audio_host.update(atel, float(dt));
        if (!vehicles.empty()) {
          fh2_audio_bridge.push_vehicle(*vehicles[0], audio_host.muted(), !audio_host.active_vo_subtitle().empty());
        }
      }

      int ww = int(fb_w), wh = int(fb_h);
      SDL_GetWindowSizeInPixels(win, &ww, &wh);
      const uint32_t rw = uint32_t(std::max(1, ww));
      const uint32_t rh = uint32_t(std::max(1, wh));

      float vp[16];
      std::array<float, 3> eye{};
      bool is_cockpit = false;
      std::string cam_name;
      const float aspect = rh > 0 ? float(rw) / float(rh) : (16.0f / 9.0f);
      CameraProjParams cam_proj = compute_vulkan_proj_params(52.0f, aspect, 0.25f, 4500.0f);
      if (photo_mode.active()) {
        const auto ppose = photo_mode.evaluate_pose();
        eye = ppose.eye;
        cam_name = "PHOTO MODE";
        build_vulkan_camera_vp_with_up(ppose.eye, ppose.target, ppose.up, ppose.fovy_deg, aspect, ppose.near_z,
                                       ppose.far_z, vp);
        cam_proj = compute_vulkan_proj_params(ppose.fovy_deg, aspect, ppose.near_z, ppose.far_z);
      } else if (autovista_active) {
        autovista.build_camera(vehicles[0]->position(), vehicles[0]->orientation(), rw, rh, vp, eye);
        cam_name = std::string("AUTOVISTA: ") + autovista.active_hotspot_title();
        const float av_near = (autovista.active_hotspot() == Fm4AutovistaController::kCockpit) ? 0.08f : 0.14f;
        cam_proj = extract_vulkan_proj_params(vp, av_near, 2500.0f);
      } else if (replay_dir.is_active()) {
        const auto rcars = replay_dir.evaluate_cars();
        const ReplayCarPose focus = !rcars.empty() ? rcars[0] : capture_replay_car_pose(*vehicles[0]);
        float track_s = 0.0f;
        if (racing_line && !racing_line->ai_line().points.empty()) {
          const auto& pts = racing_line->ai_line().points;
          double best_d2 = 1e30;
          double accum = 0.0;
          for (size_t k = 0; k < pts.size(); ++k) {
            if (k > 0) {
              accum += std::hypot(double(pts[k].x) - double(pts[k - 1].x), double(pts[k].z) - double(pts[k - 1].z));
            }
            const double dx = double(pts[k].x) - double(focus.pos[0]);
            const double dz = double(pts[k].z) - double(focus.pos[2]);
            const double d2 = dx * dx + dz * dz;
            if (d2 < best_d2) {
              best_d2 = d2;
              track_s = float(accum);
            }
          }
        }
        const auto rview = replay_dir.evaluate_camera(focus, track_s);
        eye = rview.eye;
        is_cockpit = rview.is_cockpit;
        cam_name = replay_camera_mode_name(replay_dir.camera_mode());
        build_vulkan_camera_vp(rview.eye, rview.target, rview.fovy_deg, aspect, rview.near_z, rview.far_z, vp);
        cam_proj = compute_vulkan_proj_params(rview.fovy_deg, aspect, rview.near_z, rview.far_z);
      } else if (showroom_mode) {
        const auto view = showroom_cam.current_view();
        cam_name = showroom_cam.status_label();
        const float gx = float(vehicles[0]->position().x);
        const float gy = float(vehicles[0]->position().y) + 0.55f;
        const float gz = float(vehicles[0]->position().z);
        const float dx = view.eye[0] - gx, dy = view.eye[1] - gy, dz = view.eye[2] - gz;
        const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (game_shell.is_open()) {
          const float ang = 0.62f;
          eye = {gx + std::sin(ang) * 7.0f, gy + 1.35f, gz + std::cos(ang) * 7.0f};
          build_vulkan_camera_vp(eye, {gx, gy, gz}, 38.0f, aspect, 0.15f, 1200.0f, vp);
          cam_proj = compute_vulkan_proj_params(38.0f, aspect, 0.15f, 1200.0f);
        } else if (dist < 3.6f || dist > 18.0f) {
          const float ang = 0.65f + elapsed_sec * 0.25f;
          eye = {gx + std::sin(ang) * 5.6f, gy + 1.25f, gz + std::cos(ang) * 5.6f};
          build_vulkan_camera_vp(eye, {gx, gy, gz}, 38.0f, aspect, 0.15f, 1200.0f, vp);
          cam_proj = compute_vulkan_proj_params(38.0f, aspect, 0.15f, 1200.0f);
        } else {
          eye = view.eye;
          const float sr_fov = std::clamp(view.fovy_deg, 32.0f, 52.0f);
          build_vulkan_camera_vp(view.eye, {gx, gy, gz}, sr_fov, aspect, 0.15f, 1200.0f, vp);
          cam_proj = compute_vulkan_proj_params(sr_fov, aspect, 0.15f, 1200.0f);
        }
      } else {
        auto cview = cam_rig.update_and_evaluate(*vehicles[0], float(dt));
        if (!cview.is_cockpit) {
          double cam_gy = 0.0;
          if (backend->collision().sample_height(cview.eye[0], cview.eye[2], cam_gy)) {
            cview.eye[1] = std::max(cview.eye[1], float(cam_gy) + 1.15f);
          }
        }
        eye = cview.eye;
        is_cockpit = cview.is_cockpit;
        cam_name = drive_camera_mode_name(cam_rig.mode());
        build_vulkan_camera_vp(cview.eye, cview.target, cview.fovy_deg, aspect, cview.near_z, cview.far_z, vp);
        cam_proj = compute_vulkan_proj_params(cview.fovy_deg, aspect, cview.near_z, cview.far_z);
      }

      const bool fullscreen_overlay = !game_shell.is_open() && is_fullscreen_overlay_screen(ui4_host.active_screen());
      const bool want_mirror = !autovista_active && !fullscreen_overlay && should_show_rearview_mirror(is_cockpit) &&
                               gpu_host.has_rearview_mirror();
      const std::string display_track_label = resolve_track_label(track_label, track_label);
      if (fh2_boot_flow.enabled() && !vehicles.empty()) {
        const drive::Vec3 p_now = vehicles[0]->position();
        fh2_flow_stage_driven_m += std::hypot(p_now.x - fh2_flow_last_pos.x, p_now.z - fh2_flow_last_pos.z);
        fh2_flow_last_pos = p_now;
        const auto flow_act =
            fh2_boot_flow.step(vfs, ui4_host, dt, fh2_flow_in, /*world_ready=*/true, fh2_flow_stage_driven_m, false, 1);
        if (flow_act.stage_changed) {
          fh2_flow_stage_driven_m = 0.0;
          if (flow_act.request_start_road_trip) (void)start_fh2_road_trip_live(0);
          if (flow_act.request_start_championship) (void)start_fh2_championship_live(1);
          if (flow_act.request_save_profile && !cfg.no_save && fh2_session) (void)fh2_session->save(nullptr);
        }
      }
      if (fh2_boot_flow.render_fullscreen_stage(&renderer, ui_bridge, vfs, dt, rw, rh, ui_list)) {
        // Active FMV or Starter Car Picker rendered fullscreen.
      } else if (game_shell.is_open()) {
        ensure_shell_visible_artwork();
        ui_list.clear();
        const Fh2RetailMenuContext fh2_mctx = is_fh2 ? build_fh2_retail_menu_ctx(double(elapsed_sec))
                                                     : Fh2RetailMenuContext{};
        if (!is_fh2 || !draw_fh2_retail_shell_screen(game_shell, fh2_mctx, rw, rh, ui_list)) {
          game_shell.render(ui_list, rw, rh, display_track_label, active_car_label);
        }
      } else if (autovista_active) {
        ui_list.clear();
        const auto av_specs = build_autovista_specs();
        autovista.build_hud(ui_list, rw, rh, vp, vehicles[0]->position(), vehicles[0]->orientation(), av_specs);
      } else {
        const auto mm_cars = build_minimap_markers();
        const std::string career_line = build_career_status();
        const std::string radio_line = audio_host.now_playing_label();
        const auto ui_vm = build_ui_view_model(career_line, radio_line, double(elapsed_sec));
        const std::string active_hub = active_fh2_hub_name();
        const Fh2RetailMenuContext fh2_mctx = is_fh2 ? build_fh2_retail_menu_ctx(double(elapsed_sec))
                                                     : Fh2RetailMenuContext{};
        HudModeOverlay mode_ov = build_mode_overlay(false);
        mode_ov.show_mirror = want_mirror;
        if (is_fh2 && !showroom_mode && !mode_ov.hide_all_hud && !fullscreen_overlay &&
            ui4_host.active_screen() == MultiGameUiScreen::kHud) {
          mode_ov.has_view_proj = true;
          std::copy(vp, vp + 16, mode_ov.view_proj.begin());
          mode_ov.camera_eye = eye;
          mode_ov.drivatar_tags.reserve(fh2_road_ai.drivatars().size());
          for (const auto& dr : fh2_road_ai.drivatars()) {
            if (!dr.active) continue;
            mode_ov.drivatar_tags.push_back(DrivatarHudTag{
                {float(dr.position.x), float(dr.position.y), float(dr.position.z)},
                dr.name,
                dr.car_class,
                dr.pi,
            });
          }
          if (fh2_h2h.active() && fh2_h2h.rival_vehicle()) {
            const drive::Vec3 hp = fh2_h2h.rival_vehicle()->position();
            mode_ov.drivatar_tags.push_back(DrivatarHudTag{
                {float(hp.x), float(hp.y), float(hp.z)},
                fh2_h2h.rival_name() + " [H2H]",
                "H2H",
                800,
            });
          }
        }
        bool fh2_retail_hud_drawn = false;
        build_gpu_hud(renderer, ui_bridge, gauge_host, &ui4_host, ui_vm, float(dt), *vehicles[0], consumables[0],
                      racing_line ? director.racer(0) : nullptr, racing_line, mm_cars, total_cars, tel_page, is_fh2,
                      active_hub, badge, active_car_label, display_track_label, gpu_label, cam_name, radio_line,
                      audio_host.active_vo_subtitle(), career_line, mode_ov, rw, rh, cfg.metric_units, ui_list,
                      is_fh2 ? &fh2_mctx : nullptr, &fh2_retail_hud_drawn);
        if (ui4_host.active_screen() == MultiGameUiScreen::kHud) {
          fh2_boot_flow.render_hud_objective_banner(rw, rh, ui_list);
        }
        const std::string cd_label = race_flow.countdown_label();
        if (!cd_label.empty() && ui4_host.active_screen() == MultiGameUiScreen::kHud && !fh2_retail_hud_drawn) {
          const uint32_t cd_acc = is_fm4 ? ui::rgba(198, 28, 42, 255)
                                         : (is_fm3 ? ui::rgba(220, 44, 40, 255) : ui::rgba(246, 152, 24, 255));
          game_shell.render_countdown_overlay(ui_list, rw, rh, cd_label, race_flow.countdown_progress_01(), cd_acc);
        }
      }
      last_ui_hits.assign(ui_list.hits().begin(), ui_list.hits().end());
      flush_ui_atlas_patches();
      renderer.set_ui(ui_list.items());
      update_cockpit_gauge_overlay(is_cockpit);
      update_rearview_mirror(rw, rh, want_mirror);

      const auto poses = build_poses_with_fx(is_cockpit);
      sync_multi_game_motion_objects(renderer, poses, car_half_extents);
      gpu_host.set_frame_state(vp, eye, sky_sample, poses, has_tod ? &tod_state : nullptr, elapsed_sec);
      push_frame_vfx(eye, elapsed_sec);
      renderer.set_camera_projection(cam_proj.near_z, cam_proj.far_z, cam_proj.proj00, cam_proj.proj11);
      renderer.set_camera_vp(vp);
      sync_post_and_lut(vp, cam_proj, is_cockpit, sim_paused ? 0.0f : float(dt), elapsed_sec);

      if (photo_mode.active() && actions.photo_capture) {
        ui_list.clear();
        flush_ui_atlas_patches();
        renderer.set_ui(ui_list.items());
        FrameConstants pfc{};
        std::vector<uint8_t> prgba;
        std::string perr;
        if (renderer.render_offscreen(pfc, rw, rh, prgba, perr)) {
          for (size_t pi = 3; pi < prgba.size(); pi += 4) prgba[pi] = 255;
          MultiGamePhotoMode::apply_photo_grade_rgba(prgba.data(), rw, rh, photo_mode.settings());
          char fname[128];
          std::snprintf(fname, sizeof(fname), "shift_photo_%03u.png", ++photo_seq);
          if (stbi_write_png(fname, int(rw), int(rh), 4, prgba.data(), int(rw * 4u))) {
            std::printf("[%s] photo-wrote %s (%ux%u, preset=%s)\n", badge.c_str(), fname, rw, rh,
                        photo_filter_preset_name(photo_mode.settings().preset));
          }
        }
      }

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
      if (fm4_career && !fm4_save_path.empty()) (void)fm4_career->save(fm4_save_path, nullptr);
    }
    shutdown_vfs_audio_adapter(fh2_audio_bridge, audio_host, badge, cfg.audit_out_path);
    input_host.shutdown();
    renderer.wait_idle();
    gpu_host.shutdown();
    return 0;
  }

  // Headless deterministic drive/race/showroom + SPVA parity runner.
  const double total_sec = std::clamp(cfg.seconds > 0.0 ? cfg.seconds : 1.5, 0.05, 60.0);
  const int total_steps = std::max(1, int(std::round(total_sec / drive::Vehicle::kStep)));
  const int rewind_start_step = cfg.rewind_demo ? std::max(12, int(total_steps * 0.65)) : total_steps + 1;
  const int replay_start_step = cfg.replay_demo ? std::max(12, int(total_steps * 0.65)) : total_steps + 1;
  double fh2_driven_m = 0.0;
  double fh2_peak_spd_mps = 0.0;

  MultiGameHeadlessParityCallbacks parity_cb;
  parity_cb.step_sim = [&](int step, bool interactive_player, const drive::Input& input) {
    if (autovista_active) {
      if (step == std::max(1, total_steps / 2)) autovista.trigger_engine_rev();
      autovista.step(float(drive::Vehicle::kStep));
      update_field_fx(float(drive::Vehicle::kStep));
    } else if (showroom_mode) {
      showroom_cam.advance(float(drive::Vehicle::kStep));
      update_field_fx(float(drive::Vehicle::kStep));
    } else if (cfg.rewind_demo && step >= rewind_start_step && rewind_buf.can_rewind()) {
      if (!rewind_buf.is_rewinding()) (void)rewind_buf.begin_rewind();
      auto vcopy = snapshot_vehicles_vec();
      (void)rewind_buf.step_rewind(drive::Vehicle::kStep, vcopy, consumables, pit_ctrls);
      restore_vehicles_vec(vcopy);
      update_field_fx(float(drive::Vehicle::kStep));
      (void)cam_rig.update_and_evaluate(*vehicles[0], float(drive::Vehicle::kStep));
    } else if (cfg.replay_demo && step >= replay_start_step) {
      if (!replay_dir.is_active()) (void)replay_dir.enter_replay();
      replay_dir.step(drive::Vehicle::kStep);
    } else {
      step_field(interactive_player, input);
      if (cfg.pit_demo && !pit_ctrls.empty() && pit_ctrls[0].state == drive::PitState::kPitEntry &&
          step >= std::max(1, total_steps / 2)) {
        pit_ctrls[0].state = drive::PitState::kPitServicing;
        pit_ctrls[0].service_timer_s = 1.8;
      }
      (void)cam_rig.update_and_evaluate(*vehicles[0], float(drive::Vehicle::kStep));
    }
    if (!vehicles.empty()) {
      const double cur_rpm = vehicles[0]->rpm();
      if (have_prev_player_rpm) {
        player_rpm_rate = std::clamp((cur_rpm - prev_player_rpm) / drive::Vehicle::kStep, -30000.0, 30000.0);
      }
      prev_player_rpm = cur_rpm;
      have_prev_player_rpm = true;
      const double spd_abs = std::fabs(vehicles[0]->speed());
      fh2_driven_m += spd_abs * drive::Vehicle::kStep;
      fh2_peak_spd_mps = std::max(fh2_peak_spd_mps, spd_abs);
    }
  };
  parity_cb.eval_camera = [&](int step, const drive::CameraView* lock_view, MultiGameParityFrame& out) {
    const float aspect = fb_h > 0 ? float(fb_w) / float(fb_h) : (16.0f / 9.0f);
    CameraProjParams cam_proj = compute_vulkan_proj_params(52.0f, aspect, 0.25f, 4500.0f);
    if (lock_view) {
      out.eye = {float(lock_view->eye[0]), float(lock_view->eye[1]), float(lock_view->eye[2])};
      const std::array<float, 3> tgt{float(lock_view->eye[0] + lock_view->forward[0] * 10.0),
                                     float(lock_view->eye[1] + lock_view->forward[1] * 10.0),
                                     float(lock_view->eye[2] + lock_view->forward[2] * 10.0)};
      const std::array<float, 3> up{float(lock_view->up[0]), float(lock_view->up[1]), float(lock_view->up[2])};
      const float fov = float(lock_view->fov_degrees);
      const float near_z = float(lock_view->near_clip);
      build_vulkan_camera_vp_with_up(out.eye, tgt, up, fov, aspect, near_z, 4500.0f, out.vp);
      cam_proj = compute_vulkan_proj_params(fov, aspect, near_z, 4500.0f);
      out.cam_name = "LOCKED";
    } else if (cfg.photo_mode) {
      const drive::Vec3 p = vehicles[0]->position();
      const drive::Vec3 fwd = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
      photo_mode.set_ground_floor_y(float(p.y));
      photo_mode.enter({float(p.x), float(p.y), float(p.z)}, float(std::atan2(fwd.x, fwd.z)), 0.72f, 5.4f, 1.35f);
      photo_mode.adjust_roll(-4.5f);
      const auto ppose = photo_mode.evaluate_pose();
      out.eye = ppose.eye;
      out.cam_name = "PHOTO MODE";
      build_vulkan_camera_vp_with_up(ppose.eye, ppose.target, ppose.up, ppose.fovy_deg, aspect, ppose.near_z,
                                     ppose.far_z, out.vp);
      cam_proj = compute_vulkan_proj_params(ppose.fovy_deg, aspect, ppose.near_z, ppose.far_z);
    } else if (autovista_active) {
      autovista.build_camera(vehicles[0]->position(), vehicles[0]->orientation(), fb_w, fb_h, out.vp, out.eye);
      out.cam_name = std::string("AUTOVISTA: ") + autovista.active_hotspot_title();
      const float av_near = (autovista.active_hotspot() == Fm4AutovistaController::kCockpit) ? 0.08f : 0.14f;
      cam_proj = extract_vulkan_proj_params(out.vp, av_near, 2500.0f);
    } else if (showroom_mode) {
      const auto view = showroom_cam.current_view();
      out.cam_name = showroom_cam.status_label();
      const float gx = float(vehicles[0]->position().x);
      const float gy = float(vehicles[0]->position().y) + 0.55f;
      const float gz = float(vehicles[0]->position().z);
      const float ang = 0.65f + float(double(step) * drive::Vehicle::kStep) * 0.25f;
      out.eye = game_shell.is_open()
                    ? std::array<float, 3>{gx + std::sin(0.62f) * 7.0f, gy + 1.35f, gz + std::cos(0.62f) * 7.0f}
                    : std::array<float, 3>{gx + std::sin(ang) * 5.6f, gy + 1.25f, gz + std::cos(ang) * 5.6f};
      const float sr_fov = std::clamp(view.fovy_deg, 32.0f, 52.0f);
      build_vulkan_camera_vp(out.eye, {gx, gy, gz}, sr_fov, aspect, 0.15f, 1200.0f, out.vp);
      cam_proj = compute_vulkan_proj_params(sr_fov, aspect, 0.15f, 1200.0f);
    } else {
      auto cview = cam_rig.update_and_evaluate(*vehicles[0], 0.0f);
      if (!cview.is_cockpit) {
        double cam_gy = 0.0;
        if (backend->collision().sample_height(cview.eye[0], cview.eye[2], cam_gy)) {
          cview.eye[1] = std::max(cview.eye[1], float(cam_gy) + 1.15f);
        }
      }
      out.eye = cview.eye;
      out.is_cockpit = cview.is_cockpit;
      out.cam_name = drive_camera_mode_name(cam_rig.mode());
      build_vulkan_camera_vp(cview.eye, cview.target, cview.fovy_deg, aspect, cview.near_z, cview.far_z, out.vp);
      cam_proj = compute_vulkan_proj_params(cview.fovy_deg, aspect, cview.near_z, cview.far_z);
    }
    out.near_z = cam_proj.near_z;
    out.far_z = cam_proj.far_z;
    out.proj00 = cam_proj.proj00;
    out.proj11 = cam_proj.proj11;
  };
  parity_cb.build_ui = [&](int step, const MultiGameParityFrame& cam, ui::List& out_ui,
                           std::vector<Fh1UiTextNode>& out_nodes) {
    const std::string display_track_label = resolve_track_label(track_label, track_label);
    const double t_s = double(step) * drive::Vehicle::kStep;
    const Fh2RetailMenuContext fh2_mctx = is_fh2 ? build_fh2_retail_menu_ctx(t_s) : Fh2RetailMenuContext{};
    if (game_shell.is_open() && !cfg.photo_mode) {
      ensure_shell_visible_artwork();
      if (!is_fh2 || !draw_fh2_retail_shell_screen(game_shell, fh2_mctx, fb_w, fb_h, out_ui)) {
        game_shell.render(out_ui, fb_w, fb_h, display_track_label, active_car_label);
      }
      out_nodes.push_back({"shell/active", active_car_label, {0.0f, 0.0f, float(fb_w), float(fb_h)}, true, "shell"});
      return;
    }
    const auto mm_cars = build_minimap_markers();
    const std::string career_line = build_career_status();
    const std::string radio_line = audio_host.now_playing_label();
    const auto ui_vm = build_ui_view_model(career_line, radio_line, t_s);
    HudModeOverlay mode_ov = build_mode_overlay(cam.hide_hud);
    mode_ov.show_mirror =
        !cam.hide_hud && should_show_rearview_mirror(cam.is_cockpit) && gpu_host.has_rearview_mirror();
    build_gpu_hud(renderer, ui_bridge, gauge_host, !cam.hide_hud ? &ui4_host : nullptr, ui_vm,
                  float(drive::Vehicle::kStep), *vehicles[0], consumables[0], racing_line ? director.racer(0) : nullptr,
                  racing_line, mm_cars, total_cars, tel_page, is_fh2, active_fh2_hub_name(), badge, active_car_label,
                  display_track_label, gpu_label, cam.cam_name, radio_line, audio_host.active_vo_subtitle(),
                  career_line, mode_ov, fb_w, fb_h, cfg.metric_units, out_ui, is_fh2 ? &fh2_mctx : nullptr);
    export_real_ui4_nodes(out_ui.items(), ui4_host.active_scene_name(), fb_w, fb_h, out_nodes);
  };
  parity_cb.render_frame = [&](int step, const MultiGameParityFrame& cam, const ui::List& ui_items,
                               std::vector<uint8_t>& out_rgba, std::string& rerr) -> bool {
    flush_ui_atlas_patches();
    renderer.set_ui(ui_items.items());
    update_cockpit_gauge_overlay(cam.is_cockpit);
    update_rearview_mirror(fb_w, fb_h, !cam.hide_hud && should_show_rearview_mirror(cam.is_cockpit));
    const auto poses = build_poses_with_fx(cam.is_cockpit);
    sync_multi_game_motion_objects(renderer, poses, car_half_extents);
    const float shot_time_sec = float(double(step) * drive::Vehicle::kStep);
    gpu_host.set_frame_state(cam.vp, cam.eye, sky_sample, poses, has_tod ? &tod_state : nullptr, shot_time_sec);
    push_frame_vfx(cam.eye, shot_time_sec);
    renderer.set_camera_projection(cam.near_z, cam.far_z, cam.proj00, cam.proj11);
    renderer.set_camera_vp(cam.vp);
    CameraProjParams cp{cam.near_z, cam.far_z, cam.proj00, cam.proj11};
    sync_post_and_lut(cam.vp, cp, cam.is_cockpit, 0.0f, shot_time_sec);
    FrameConstants dummy_fc{};
    if (!renderer.render_offscreen(dummy_fc, fb_w, fb_h, out_rgba, rerr)) return false;
    if (cfg.photo_mode) MultiGamePhotoMode::apply_photo_grade_rgba(out_rgba.data(), fb_w, fb_h, photo_mode.settings());
    return true;
  };
  parity_cb.sample_audio = [&](bool hb) { return build_live_audio_telemetry(hb); };
  parity_cb.write_audio_wav = [&](const std::filesystem::path& wav_p,
                                  const std::vector<audio::LiveAudioTelemetry>& frames, std::string& summary) -> bool {
    audio::MultiTitleAudioStats astats{};
    std::string aerr;
    if (!audio_host.render_wav_capture(wav_p, frames, drive::Vehicle::kStep, &astats, &aerr)) {
      std::fprintf(stderr, "[%s] audio-out failed: %s\n", badge.c_str(), aerr.c_str());
      return false;
    }
    summary = "audio-wrote " + wav_p.string() + " (" + std::to_string(astats.total_frames) + " frames @ " +
              std::to_string(astats.sample_rate) + "Hz, real_xma=" + (audio_host.using_real_xma_engine() ? "1" : "0") +
              ")";
    return true;
  };
  parity_cb.set_ui_screen = [&](MultiGameUiScreen s) { ui4_host.set_screen(s); };
  parity_cb.get_ui_screen = [&]() { return ui4_host.active_screen(); };
  parity_cb.player_vehicle = [&]() -> const drive::Vehicle* { return vehicles.empty() ? nullptr : vehicles[0].get(); };
  parity_cb.export_profile = [&](const std::filesystem::path& out_dir) {
    if (is_fh2) {
      export_fh2_profile_snapshot(fh2_retail_mirror, have_fh2_retail_mirror, active_car_label, fh2_driven_m,
                                  fh2_peak_spd_mps, out_dir, cfg.import_dir);
    }
  };
  if (is_fh2) attach_fh2_parity_hooks(parity_cb);
  const int rc = run_multi_game_headless_parity(cfg, renderer, game_id, badge, fb_w, fb_h, parity_cb);
  gpu_host.shutdown();
  return rc;
}

}  // namespace carview
