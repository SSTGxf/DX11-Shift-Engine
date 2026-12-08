#include "runtime/game_session.h"

#include <algorithm>
#include <cstdio>

#include "engine_overlay_ui.h"
#include "render/render_depth.h"
#include "rhi/rhi.h"
#include "runtime/asset_audit.h"
#include "runtime/session_settings_applier.h"
#include "screens/engine_pause_menu.h"
#include "screens/engine_settings_menu.h"
#include "shift/core/string_utils.h"
#include "ui.h"
#include "ui4_chrome.h"

namespace carview {

namespace fs = std::filesystem;
using shift::core::lower_ascii;

GameSession::~GameSession() {
  shutdown_runtime();
}

void GameSession::shutdown_runtime() {
  if (loc_resolver_installed) {
    carview::ui4::set_make_name_resolver({});
    loc_resolver_installed = false;
  }
  world::AnimatedWorldSystem::clear_last_ground(nullptr);
  if (win) {
    SDL_DestroyWindow(win);
    win = nullptr;
  }
  if (sdl_initialized) {
    SDL_Quit();
    sdl_initialized = false;
  }
}

void GameSession::init_localization() {
  const std::string req_lang = cfg->language.empty() ? std::string("EN") : cfg->language;
  canonical_lang = shift::catalog::StringTableResolver::canonical_locale_code(req_lang);
  if (caps.uses_third_party_procedural) return;
  (void)loc.load_from_vfs(vfs, req_lang);
  if (catalog) {
    for (const auto& m : catalog->makes()) loc.register_make(m.manufacturer_code, m.display_name, m.icon_path);
  }
  carview::ui4::set_make_name_resolver(
      [this](std::string_view code) { return loc.lookup_make_name(code).value_or(std::string{}); });
  loc_resolver_installed = true;
  std::printf("[%s] locale: requested=%s canonical=%s tables=%zu entries=%zu\n", badge.c_str(), req_lang.c_str(),
              canonical_lang.c_str(), loc.table_count(), loc.entry_count());
  ui::set_text_lookup([this](const std::string& ref) -> std::string {
    if (auto resolved = loc.resolve(ref)) return *resolved;
    return ref;
  });
}

std::string GameSession::resolve_localized_text(std::string_view raw, std::string_view fallback) const {
  if (auto resolved = loc.resolve(raw)) return *resolved;
  if (!raw.empty() && !shift::catalog::StringTableResolver::is_unresolved_key(raw)) return std::string(raw);
  return std::string(fallback);
}

std::string GameSession::resolve_car_label(std::string_view media_name) const {
  std::string lookup(media_name);
  if (lower_ascii(lookup).ends_with("_slod") && lookup.size() > 5u) lookup.resize(lookup.size() - 5u);
  if (catalog) {
    if (const auto* c = catalog->find_car_by_media(lookup)) {
      const auto* mk = catalog->find_make(c->make_id);
      return loc.resolve_car_name(c->display_name, c->media_name, mk ? mk->display_name : std::string_view{});
    }
  }
  return loc.resolve_car_name({}, lookup, {});
}

std::string GameSession::resolve_make_label(int64_t make_id, std::string_view media_name) const {
  std::string raw_make;
  if (catalog) {
    if (const auto* mk = catalog->find_make(make_id)) raw_make = mk->display_name;
  }
  return loc.resolve_make_name(raw_make, media_name);
}

std::string GameSession::resolve_track_label(std::string_view media_stem, std::string_view fallback) const {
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
}

bool GameSession::init_gpu_and_ui(int& out_exit_code) {
  reset_multi_game_asset_audit(game_id);
  fb_w = std::clamp(cfg->width, 320u, 3840u);
  fb_h = std::clamp(cfg->height, 180u, 2160u);

  if (!cfg->headless) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | SDL_INIT_JOYSTICK | SDL_INIT_AUDIO)) {
      std::fprintf(stderr, "carview(%s): SDL_Init failed: %s\n", game_id.c_str(), SDL_GetError());
      out_exit_code = 1;
      return false;
    }
    sdl_initialized = true;
    Renderer::preload_sdl_vulkan_library();
    const std::string title = "Shift Engine [" + badge + "] — " + track_label;
    win =
        SDL_CreateWindow(title.c_str(), int(fb_w), int(fb_h),
                         SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_HIDDEN);
    if (!win) {
      std::fprintf(stderr, "carview(%s): SDL_CreateWindow failed: %s\n", game_id.c_str(), SDL_GetError());
      out_exit_code = 1;
      return false;
    }
    SDL_PumpEvents();
  }

  Renderer::Options ropts{};
  ropts.window = win;
  ropts.validation = cfg->validation;
  ropts.msaa = std::clamp(cfg->msaa, 1u, 4u);
  ropts.anisotropy = cfg->cli_aniso_explicit ? cfg->cli_graphics.anisotropy : 4.0f;
  configure_multi_game_depth_options(ropts.reverse_z, ropts.backface_cull);
  ropts.post.enabled = cfg->post_on;
  ropts.post.bloom = (cfg->bloom_flag != 0);
  ropts.post.exposure = (cfg->exposure_given > 0.0) ? float(cfg->exposure_given) : 0.36f;
  ropts.graphics = cfg->cli_graphics;
  if (!cfg->cli_scale_explicit && ropts.graphics.render_height == 0u) ropts.graphics.scale = 0;
  if (!cfg->cli_ssao_explicit && cfg->graphics_preset != "retail_360") ropts.graphics.ssao = modern::SsaoQuality::kHigh;
  if (!cfg->cli_sscs_explicit && cfg->graphics_preset != "retail_360") {
    ropts.graphics.contact_shadows = modern::ContactShadows::kHigh;
  }
  if (!cfg->cli_aa_explicit) ropts.graphics.aa = modern::AaMode::kFxaaWorld;
  if (lower_ascii(cfg->shadows_flag) != "off") {
    ropts.shadow.size = 2048;
    ropts.shadow.cascades = 3;
    ropts.shadow.taps = 4;
    ropts.shadow.radius = 40.0f;
  }
  shift::rhi::BackendKind parsed_backend = shift::rhi::BackendKind::Auto;
  if (shift::rhi::try_parse_backend_kind(cfg->graphics_backend, parsed_backend)) {
    ropts.requested_backend = parsed_backend;
  }
  std::string err;
  if (!sys.renderer.init(ropts, err)) {
    std::fprintf(stderr, "carview(%s): GPU Renderer init failed: %s\n", game_id.c_str(), err.c_str());
    out_exit_code = 1;
    return false;
  }
  if (cfg->display_brightness_explicit) {
    sys.renderer.set_display_brightness_offset(Renderer::brightness_offset_for(cfg->display_brightness));
  }
  overlay_ui::set_active_game(game_id);
  perf_overlay.init(cfg->cli_perf_overlay, sys.renderer, win);
  pause_menu = std::make_unique<EnginePauseMenu>();
  settings_menu = std::make_unique<EngineSettingsMenu>();
  live_metric_units = cfg->metric_units;
  live_audio_cfg = cfg->audio_cfg;

  ui::set_gpu_atlas_mode(true);
  ui::atlas_reset();
  const size_t loaded_vfonts = load_disc_vfonts_from_vfs(vfs, game_id);
  std::fprintf(stderr, "[%s] vfonts: loaded=%zu vector_fonts=%d\n", badge.c_str(), loaded_vfonts,
               ui::vector_fonts_loaded() ? 1 : 0);

  init_color_luts();
  const auto& active_gfx = sys.renderer.graphics_settings();
  std::printf("[%s] gpu: %s (%ux MSAA, backend=%s, csm=%ux%u, post=%d ssao=%s bloom=%d lut=%d, sscs=%s, aa=%s)\n",
              badge.c_str(), sys.renderer.device_name().c_str(), sys.renderer.samples(),
              sys.renderer.active_backend_label().c_str(), ropts.shadow.size, ropts.shadow.cascades,
              sys.renderer.post() ? 1 : 0, ssao_quality_label(active_gfx.ssao), ropts.post.bloom ? 1 : 0,
              (has_tod_lut || has_track_lut) ? 1 : 0, modern::contact_shadows_name(active_gfx.contact_shadows),
              aa_mode_label(active_gfx.aa));
  gpu_label = sys.renderer.device_name();

  if (!sys.gpu_host.init(err) || !sys.gpu_host.upload_sky_dome(sky_sample, err)) {
    std::fprintf(stderr, "carview(%s): SceneHost init failed: %s\n", game_id.c_str(), err.c_str());
    out_exit_code = 1;
    return false;
  }
  if (showroom_mode) {
    const std::string room_lo = lower_ascii(showroom_room);
    if (room_lo == "uiautoshow" || room_lo == "uiworkshop" || room_lo == "uipaintshop" || room_lo == "uiwhite" ||
        room_lo == "uilivery" || room_lo == "uiupgrades") {
      sys.gpu_host.set_showroom_interior(true);
    }
  }
  if (sys.renderer.post() && ((has_tod && has_tod_lut) || (!has_tod && has_track_lut))) {
    sys.gpu_host.set_external_post_lut_active(true);
  }
  if (has_tod) sys.gpu_host.set_moon_phase(tod_clock.moon_phase());
  title->on_gpu_ready(*this);
  (void)sys.gpu_host.upload_environment_cubemap(vfs, backend->manifest().cubemap_vpath, sky_sample, err);
  if (sky_assets.loaded()) (void)sys.gpu_host.upload_sky_assets(&sky_assets, err);
  return true;
}

void GameSession::init_shell_and_audio() {
  populate_shell_catalog_and_events();
  const bool start_muted = !cfg->sound;
  if (sys.audio_host.init(vfs, game_id, start_muted, cfg->headless, nullptr)) {
    title->init_title_audio(*this, start_muted);
    if (!engine_audio_loaded && !sys.vehicles.empty()) {
      (void)load_engine_audio_for_car(car_stats.media_name, sys.vehicles[0]->params().redline_rpm);
    }
    std::printf("[%s] audio-live: dev=%d tracks=%zu muted=%d xma=%d now=%s\n", badge.c_str(),
                sys.audio_host.device_active() ? 1 : 0, sys.audio_host.discovered_track_count(),
                sys.audio_host.muted() ? 1 : 0, sys.audio_host.using_real_xma_engine() ? 1 : 0,
                sys.audio_host.now_playing_label().c_str());
  }
  sys.cam_rig.set_mode(parse_camera_mode_arg(cfg->view));
  if (!sys.vehicles.empty()) sys.cam_rig.reset_smoothing(*sys.vehicles[0]);
}

bool GameSession::init_all(const DriveConfig& config, const shift::IGameModule& mod, int& out_exit_code) {
  cfg = &config;
  game_module = &mod;
  const shift::GameDescriptor& desc = mod.descriptor();
  game_id = desc.id;
  format_family = desc.format_family;
  badge = desc.short_name.empty() ? game_id : desc.short_name;
  default_car = mod.default_car_media_name();
  default_world = mod.default_world_name();
  mode_lo = lower_ascii(cfg->game_mode);
  current_hub_name = cfg->hub_name;
  game_root = cfg->game_root_given;
  base_state_root = cfg->resolved_state_paths.root.has_parent_path()
                        ? cfg->resolved_state_paths.root.parent_path().parent_path()
                        : cfg->resolved_state_paths.root;
  mat_profile = world::material_profile_for_game(game_id);
  sys.handling_policy = drive::handling_policy_for_game(game_id);
  if (cfg->sim_steering) sys.handling_policy.simulation_steering = true;

  caps = title->caps();
  if (!title->mount_and_open_catalog(*this, out_exit_code)) return false;
  std::printf("[%s] catalog: profile=%s tables=%zu cars=%zu tracks=%zu events=%zu\n", badge.c_str(),
              catalog->schema_info().detected_profile.c_str(), catalog->schema_info().table_count,
              catalog->cars().size(), catalog->tracks().size(), catalog->events().size());

  init_localization();

  std::string requested_world;
  if (!cfg->world_dir.empty()) {
    requested_world = cfg->world_dir.filename().string();
    if (requested_world.empty()) requested_world = cfg->world_dir.string();
  }
  showroom_mode =
      cfg->showroom || cfg->autovista || (!requested_world.empty() && is_showroom_world_name(requested_world));
  showroom_room = cfg->showroom_room;
  if (showroom_room.empty() && !requested_world.empty() && is_showroom_world_name(requested_world)) {
    showroom_room = requested_world;
  }
  if (showroom_room.empty()) {
    showroom_room = caps.default_showroom_room.empty() ? default_world : caps.default_showroom_room;
  }

  if (!title->open_world_backend(*this, out_exit_code)) return false;
  std::printf("[%s] world: %s\n", badge.c_str(), backend->summary().c_str());

  resolve_extracted_media_dirs();
  init_sky_and_tod();
  if (!init_gpu_and_ui(out_exit_code)) return false;
  if (!upload_initial_world(out_exit_code)) return false;
  if (!upload_initial_car_and_livery(out_exit_code)) return false;

  discover_cars_and_build_grid();
  init_surface_table_and_vehicles();
  init_world_vfx_and_anim();
  title->on_world_and_grid_ready(*this);
  update_field_fx(0.0f);
  init_pillar4_subsystems();
  init_shell_and_audio();
  if (settings_menu) {
    hydrate_session_settings(settings_menu->page(), cfg->args, make_settings_targets());
  }
  return true;
}

}  // namespace carview
