#include "photo_mode.h"
#include "screens/photo_mode_session.h"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <vector>

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image.h>
#include <stb_image_write.h>

#include "drive/save.h"
#include "settings_page.h"
#include "ui4_chrome.h"

namespace {

int g_fails = 0;

void check(bool cond, const char* msg) {
  if (!cond) {
    std::fprintf(stderr, "FAIL: %s\n", msg);
    ++g_fails;
  }
}

void test_limits_and_settings() {
  const auto stock = carview::PhotoLimits::from_settings(false, false);
  const auto wider = carview::PhotoLimits::from_settings(true, true);
  check(std::fabs(stock.max_height - 2.0) < 1e-6, "stock max_height = 2m");
  check(std::fabs(stock.cylinder_radius - 100.0) < 1e-6, "stock cylinder_radius = 100m");
  check(!stock.through_walls, "stock through_walls = false");
  check(std::fabs(wider.max_height - 30.0) < 1e-6, "wider max_height = 30m");
  check(std::fabs(wider.cylinder_radius - 300.0) < 1e-6, "wider cylinder_radius = 300m");
  check(std::fabs(wider.min_fov_deg - 1.0) < 1e-6, "wider min_fov = 1 deg");
  check(wider.through_walls, "wider through_walls = true");

  carview::SettingsPage sp;
  sp.load({"--photo-through-walls", "--photo-wider-limits"});
  const auto ls = sp.live_settings();
  check(ls.photo_through_walls, "SettingsPage parses --photo-through-walls");
  check(ls.photo_wider_limits, "SettingsPage parses --photo-wider-limits");
  check(sp.value("photo camera through walls") == "on", "SettingsPage row value through walls");
  check(sp.value("wider photo limits") == "on", "SettingsPage row value wider limits");
}

void test_camera_clamping_and_autofocus() {
  carview::PhotoCamera cam;
  const std::array<double, 3> anchor = {100.0, 10.0, 200.0};
  auto flat_ground = [](double, double, double, double& gy) {
    gy = 10.0;
    return true;
  };
  cam.reset(anchor, 0.0, carview::PhotoLimits::from_settings(false, false));

  // Push straight up for 5 seconds under stock limits -> capped at 10 + 2 = 12 m.
  carview::PhotoCameraInput up{};
  up.move_up = 1.0f;
  for (int i = 0; i < 60; ++i) cam.step(0.1, up, flat_ground);
  check(cam.eye()[1] <= 12.001, "stock camera clamped to max_height 2m above ground");

  // Push straight down -> clamped above ground clearance (10.25 m).
  carview::PhotoCameraInput down{};
  down.move_up = -1.0f;
  for (int i = 0; i < 60; ++i) cam.step(0.1, down, flat_ground);
  check(cam.eye()[1] >= 10.249, "stock camera clamped above ground clearance");

  // Enable wider limits + through walls -> can climb to 30m+ and dip below ground.
  cam.set_limits(carview::PhotoLimits::from_settings(true, true));
  for (int i = 0; i < 120; ++i) cam.step(0.1, up, flat_ground);
  check(cam.eye()[1] > 25.0, "wider limits camera climbs past 25m");
  for (int i = 0; i < 200; ++i) cam.step(0.1, down, flat_ground);
  check(cam.eye()[1] < 9.5, "through_walls camera passes below terrain");

  const float dist = cam.autofocus_distance(anchor);
  check(dist >= 1.5f && dist <= 120.0f, "autofocus distance in valid range");
}

void test_effects_and_presets() {
  carview::PhotoEffects fx;
  carview::PostSettings base;
  base.enabled = true;
  base.exposure = 1.0f;
  base.contrast = 1.0f;

  fx.apply_preset(carview::PhotoPreset::kSepiaVintage);
  auto post = fx.apply_to_post(base);
  check(post.sepia > 0.7f, "Sepia Vintage sets sepia > 0.7");
  check(post.vignette_amount > 0.4f, "Sepia Vintage sets vignette > 0.4");
  check(post.dof && post.dof_max_blur > 0.3f, "Sepia Vintage enables DoF");

  fx.apply_preset(carview::PhotoPreset::kBlackAndWhite);
  post = fx.apply_to_post(base);
  check(post.desaturate < 0.01f, "B&W Classic sets desaturate to 0");

  fx.apply_preset(carview::PhotoPreset::kMotorsportAction);
  post = fx.apply_to_post(base);
  check(post.motion_blur && post.motion_blur_strength > 0.5f, "Motorsport Action enables motion blur");
  check(fx.wheel_blur_omega_boost() > 40.0f, "Motorsport Action boosts wheel blur omega");
}

void test_supersample_accumulator() {
  carview::PhotoAccumulator acc;
  acc.begin(4, 4, 4);
  check(acc.active() && !acc.complete(), "accumulator begins active");

  float jx0 = 0, jy0 = 0, jx1 = 0, jy1 = 0;
  acc.jitter_ndc(jx0, jy0);
  std::vector<uint8_t> f0(4 * 4 * 4, 255);
  std::vector<uint8_t> f1(4 * 4 * 4, 0);
  for (size_t i = 3; i < f1.size(); i += 4) f1[i] = 255;

  check(acc.add_frame(f0, 4, 4), "add frame 0");
  acc.jitter_ndc(jx1, jy1);
  check(std::fabs(jx0 - jx1) > 1e-4f || std::fabs(jy0 - jy1) > 1e-4f, "Halton jitter varies per sample");
  check(acc.add_frame(f1, 4, 4), "add frame 1");
  check(acc.add_frame(f0, 4, 4), "add frame 2");
  check(acc.add_frame(f1, 4, 4), "add frame 3");
  check(acc.complete(), "accumulator complete after 4 samples");

  std::vector<uint8_t> out;
  uint32_t ow = 0, oh = 0;
  check(acc.resolve(out, ow, oh), "accumulator resolves");
  check(ow == 4 && oh == 4 && out.size() == 64, "resolved dimensions match");
  // Linear average of 0.0 and 1.0 is 0.5 -> sRGB ~188.
  check(out[0] >= 180 && out[0] <= 195 && out[3] == 255, "linear-space average of black+white is ~188 sRGB");
}

void test_horizon_promo_and_save_roundtrip() {
  carview::HorizonPromoTracker promo;
  promo.load({101, 102, 103, 104, 105, 106, 107, 108, 109}, 240);
  check(promo.spotted_count() == 9, "promo loaded 9 cars");

  // Simple orthographic-like identity clip matrix where (0, 0, 5) maps to (0, 0, 0.5, 1).
  float m[16] = {
      0.1f, 0, 0, 0,
      0, 0.1f, 0, 0,
      0, 0, 0.05f, 0,
      0, 0, 0, 1.0f,
  };
  const std::array<double, 3> eye = {0.0, 1.0, 0.0};
  std::vector<carview::PromoCarCandidate> cands = {
      {1219, "2002 Nissan Skyline GT-R", {0.0, 0.3, 10.0}, 2.2, true},
      {999, "Out of frame car", {50.0, 0.3, 10.0}, 2.2, false},
      {101, "Already spotted car", {1.0, 0.3, 12.0}, 2.2, false},
  };
  const auto res = promo.evaluate(m, eye, cands, true);
  check(res.visible_car_ids.size() == 2, "2 cars visible in frustum");
  check(res.newly_spotted_ids.size() == 1 && res.newly_spotted_ids[0] == 1219, "1 new car spotted (1219)");
  check(res.total_spotted == 10, "total spotted reached 10");
  check(res.milestone_reached, "10-car milestone reached");
  check(res.credits_awarded == carview::HorizonPromoTracker::kCreditsPerNewCar +
                                   carview::HorizonPromoTracker::kMilestoneBonus,
        "awarded new-car + milestone bonus credits");

  // Round-trip through DriveSave.
  drive::DriveSave sv;
  sv.car = "NIS_SkylineGTRVSpecII_02";
  sv.promo_cars = promo.save_ids();
  const std::string text = drive::save_to_text(sv);
  drive::DriveSave loaded;
  std::string err;
  check(drive::save_from_text(text, loaded, &err), "DriveSave roundtrip succeeds");
  check(loaded.promo_cars.size() == 10, "DriveSave preserved 10 promo_cars");
}

void test_png_write_and_hud_build() {
  const auto tmp_dir = std::filesystem::temp_directory_path() / "shift_photo_mode_test";
  std::error_code ec;
  std::filesystem::remove_all(tmp_dir, ec);

  std::vector<uint8_t> rgba(16 * 12 * 4);
  for (size_t i = 0; i < 16 * 12; ++i) {
    rgba[i * 4 + 0] = uint8_t((i * 13) & 255);
    rgba[i * 4 + 1] = uint8_t((i * 29) & 255);
    rgba[i * 4 + 2] = 200;
    rgba[i * 4 + 3] = 255;
  }
  std::filesystem::path saved;
  std::string err;
  check(carview::write_photo_png(tmp_dir, rgba, 16, 12, "f8test", saved, &err), "write_photo_png succeeds");
  check(std::filesystem::exists(saved), "PNG file exists on disk");

  int rw = 0, rh = 0, rc = 0;
  unsigned char* decoded = stbi_load(saved.string().c_str(), &rw, &rh, &rc, 4);
  check(decoded != nullptr && rw == 16 && rh == 12, "written PNG decodes back at 16x12");
  if (decoded) {
    check(decoded[0] == rgba[0] && decoded[1] == rgba[1] && decoded[2] == 200, "PNG pixel data lossless");
    stbi_image_free(decoded);
  }
  std::filesystem::remove_all(tmp_dir, ec);

  // Verify 516_I_EFFECTSMODE Photo Mode HUD anchors effects on right edge (x>=1000) with real slider/arrow textures.
  std::set<std::string> requested_tex;
  carview::ui4::set_texture_loader([&](const std::string& path, std::array<float, 4>& uv) {
    requested_tex.insert(path);
    uv = {0.0f, 0.0f, 0.1f, 0.1f};
    return true;
  });
  carview::PhotoModeController ctrl;
  ctrl.enter({0, 0, 0}, 0.0, carview::PhotoLimits::from_settings(false, true));
  carview::ui::List list;
  ctrl.build_hud(list, 1280.0f, 720.0f);
  carview::ui4::set_texture_loader({});
  check(!list.empty(), "PhotoModeController::build_hud emits UI shapes");
  check(requested_tex.count("HUD/PHOTOMODEFOCUSRETICLE") > 0, "Photo Mode loads PHOTOMODEFOCUSRETICLE");
  check(requested_tex.count("OPTIONS/OPT_SLIDER_FRAME") > 0, "Photo Mode loads OPT_SLIDER_FRAME");
  check(requested_tex.count("DIRTTEXTURES/STATBARFILL") > 0, "Photo Mode loads STATBARFILL");
  check(requested_tex.count("OPTIONS/OPT_BAR_ARROW") > 0, "Photo Mode loads OPT_BAR_ARROW");
  // Confirm right-edge effects column exists (x >= 1000) and left-middle drawer area is open.
  int right_items = 0;
  for (const auto& it : list.items()) {
    if (it.p[0] >= 1000.0f && it.p[1] >= 60.0f && it.p[1] <= 620.0f) ++right_items;
  }
  check(right_items >= 20, "516_I_EFFECTSMODE effects column is anchored on the right edge (x>=1000)");

  // Phase 6B: Watermark stamping, Photo Gallery list/delete, wall collision raycast, and Car Club save persistence.
  {
    std::vector<uint8_t> img(640u * 360u * 4u, 32u);
    carview::stamp_photo_watermark(img, 640, 360);
    int changed_px = 0;
    for (size_t i = 0; i < img.size(); i += 4) {
      if (img[i] != 32u || img[i + 1] != 32u || img[i + 2] != 32u) ++changed_px;
    }
    check(changed_px > 200, "stamp_photo_watermark draws visible bottom-right watermark pixels");

    const auto tmp_dir = std::filesystem::temp_directory_path() / "shift_photo_gallery_test";
    std::error_code ec;
    std::filesystem::remove_all(tmp_dir, ec);
    std::filesystem::path saved_p;
    std::string werr;
    check(carview::write_photo_png(tmp_dir, img, 640, 360, "test", saved_p, &werr, true),
          "write_photo_png with watermark succeeds");
    ctrl.open_gallery(tmp_dir);
    check(ctrl.gallery_open() && ctrl.gallery_entries().size() == 1, "Photo Gallery lists saved PNG");
    carview::ui::List gal_list;
    ctrl.build_hud(gal_list, 1280.0f, 720.0f);
    check(!gal_list.empty(), "Photo Gallery HUD renders entries");
    check(ctrl.gallery_delete_selected() && ctrl.gallery_entries().empty(), "Photo Gallery deletes selected photo");
    ctrl.close_gallery();
    std::filesystem::remove_all(tmp_dir, ec);

    // Wall collision raycast stops camera before wall when through_walls == false.
    carview::PhotoCamera wall_cam;
    wall_cam.reset({0.0, 0.0, 0.0}, 0.0, carview::PhotoLimits::from_settings(false, false));
    carview::PhotoCameraInput pin{};
    wall_cam.step(0.016, pin, {}, [](const std::array<double, 3>&, const std::array<double, 3>&, double max_d,
                                     double& hit_d) {
      if (max_d > 2.0) {
        hit_d = 2.0;
        return true;
      }
      return false;
    });
    const double d_after = std::hypot(wall_cam.eye()[0], wall_cam.eye()[2]);
    check(d_after <= 2.05, "wall_raycast clamps PhotoCamera inside wall clearance");

    // Tracking vs Panning shutter blur boost differs cleanly.
    carview::PhotoEffects pe;
    pe.shutter_speed = 80.0f;
    pe.tracking_panning = false;
    const float pan_w = pe.wheel_blur_omega_boost();
    pe.tracking_panning = true;
    const float trk_w = pe.wheel_blur_omega_boost();
    check(trk_w > pan_w, "Tracking mode gives stronger wheel blur boost than Panning");

    // Car Club DriveSave round-trip.
    drive::DriveSave cs;
    cs.car = "NIS_SkylineGTRVSpecII_02";
    cs.car_club_name = "COLORADO APEX";
    cs.car_club_tag = "APEX";
    cs.car_club_shared = {1219, 1031};
    drive::DriveSave cs_out;
    std::string serr;
    check(drive::save_from_text(drive::save_to_text(cs), cs_out, &serr), "DriveSave with Car Club round-trips");
    check(cs_out.car_club_name == "COLORADO APEX" && cs_out.car_club_tag == "APEX" &&
              cs_out.car_club_shared.size() == 2 && cs_out.car_club_shared[0] == 1219,
          "Car Club name, tag, and shared car IDs survive save round-trip");
  }
}

void test_gallery_thumbnails_and_smooth_watermark() {
  // 1. High-resolution antialiased "FORZA HORIZON" watermark produces smooth edge luminance gradients.
  constexpr uint32_t W = 1280, H = 720;
  std::vector<uint8_t> canvas(size_t(W) * H * 4, 24u);
  for (size_t i = 3; i < canvas.size(); i += 4) canvas[i] = 255u;
  carview::stamp_photo_watermark(canvas, W, H);

  // Top-left corner must remain untouched.
  check(canvas[0] == 24u && canvas[1] == 24u && canvas[2] == 24u, "smooth watermark leaves top-left photo untouched");
  std::set<uint8_t> distinct_r;
  int changed = 0;
  for (uint32_t y = H / 2; y < H; ++y) {
    for (uint32_t x = W / 2; x < W; ++x) {
      const size_t idx = (size_t(y) * W + x) * 4;
      if (canvas[idx] != 24u || canvas[idx + 1] != 24u || canvas[idx + 2] != 24u) {
        ++changed;
        distinct_r.insert(canvas[idx]);
      }
    }
  }
  check(changed > 2000, "smooth 720p watermark draws crisp high-res bottom-right badge");
  check(distinct_r.size() >= 12,
        "antialiased watermark produces smooth intermediate luminance shades (not 2-level 5x5 bitmap)");

  // Custom retail/user watermark image override composites cleanly and resets cleanly.
  std::vector<uint8_t> custom_wm(16u * 8u * 4u, 0u);
  for (size_t i = 0; i < 16u * 8u; ++i) {
    custom_wm[i * 4 + 0] = 249u;
    custom_wm[i * 4 + 1] = 0u;
    custom_wm[i * 4 + 2] = 100u;
    custom_wm[i * 4 + 3] = 220u;
  }
  carview::set_photo_watermark_image(16u, 8u, custom_wm);
  std::vector<uint8_t> custom_canvas(640u * 360u * 4u, 40u);
  for (size_t i = 3; i < custom_canvas.size(); i += 4) custom_canvas[i] = 255u;
  carview::stamp_photo_watermark(custom_canvas, 640u, 360u);
  int pink_px = 0;
  for (size_t i = 0; i < custom_canvas.size(); i += 4) {
    if (custom_canvas[i] > 150u && custom_canvas[i + 1] < 40u) ++pink_px;
  }
  check(pink_px > 200, "custom watermark RGBA image composites cleanly");
  carview::set_photo_watermark_image(0, 0, {});

  // 2. Photo Gallery thumbnail decoding (.png + .bmp), preview texture upload, and UI kImage emission.
  const auto tmp_dir = std::filesystem::temp_directory_path() / "shift_photo_thumbs_test";
  std::error_code ec;
  std::filesystem::remove_all(tmp_dir, ec);
  std::filesystem::create_directories(tmp_dir, ec);

  // Create a 320x180 gradient PNG and a 160x120 BMP in the gallery folder.
  std::vector<uint8_t> img_png(320u * 180u * 4u, 255u);
  for (uint32_t y = 0; y < 180u; ++y) {
    for (uint32_t x = 0; x < 320u; ++x) {
      const size_t i = (size_t(y) * 320u + x) * 4u;
      img_png[i + 0] = uint8_t((x * 255u) / 319u);
      img_png[i + 1] = uint8_t((y * 255u) / 179u);
      img_png[i + 2] = 180u;
      img_png[i + 3] = 255u;
    }
  }
  std::filesystem::path saved_png;
  std::string werr;
  check(carview::write_photo_png(tmp_dir, img_png, 320u, 180u, "gallery_a", saved_png, &werr, true),
        "write_photo_png creates gallery PNG");

  const auto bmp_path = tmp_dir / "gallery_b.bmp";
  std::vector<uint8_t> img_bmp(160u * 120u * 4u, 200u);
  check(stbi_write_bmp(bmp_path.string().c_str(), 160, 120, 4, img_bmp.data()) != 0, "wrote gallery BMP");

  const auto listed = carview::list_photo_gallery(tmp_dir);
  check(listed.size() == 2, "list_photo_gallery discovers both .png and .bmp photos");

  std::vector<uint8_t> thumb_rgba;
  uint32_t tw = 0, th = 0, sw = 0, sh = 0;
  check(carview::load_photo_thumbnail(saved_png, 160u, 90u, thumb_rgba, tw, th, &sw, &sh),
        "load_photo_thumbnail decodes and downsamples PNG");
  check(sw == 320u && sh == 180u && tw == 160u && th == 90u && thumb_rgba.size() == 160u * 90u * 4u,
        "load_photo_thumbnail preserves 16:9 aspect ratio and original dimensions");

  carview::PhotoModeController ctrl;
  ctrl.enter({0, 0, 0}, 0.0, carview::PhotoLimits::from_settings(false, false));
  ctrl.open_gallery(tmp_dir);
  check(ctrl.gallery_open() && ctrl.gallery_entries().size() == 2, "Photo Gallery opens with 2 photos");
  check(ctrl.gallery_has_preview() && ctrl.gallery_preview_width() > 0 && ctrl.gallery_preview_height() > 0,
        "Photo Gallery loads decoded preview texture for selected photo");

  carview::ui::List gal_list;
  ctrl.build_hud(gal_list, 1280.0f, 720.0f);
  int image_quads = 0;
  for (const auto& it : gal_list.items()) {
    if (it.kind == carview::ui::Kind::kImage) ++image_quads;
  }
  // 2 thumbnail quads + 1 large right-pane preview quad = at least 3 kImage quads!
  check(image_quads >= 3, "Photo Gallery HUD emits kImage quads for decoded thumbnails and live preview");

  ctrl.gallery_move(+1);
  check(ctrl.gallery_selected() == 1 && ctrl.gallery_has_preview(),
        "Moving gallery selection updates decoded preview texture cleanly");
  ctrl.close_gallery();
  std::filesystem::remove_all(tmp_dir, ec);
}

void test_r3_photo_scroll_units_and_glyphs() {
  // R3-UI-06: 15-slider Photo Mode vertical scroll window at 720p never collides with bottom button bar.
  const int vis = carview::PhotoModeController::visible_effect_rows(720.0f);
  check(vis > 0 && vis < carview::PhotoModeController::kRowCount,
        "Photo Mode scrolls 15 sliders inside a bounded window at 720p");

  carview::PhotoModeController ctrl;
  ctrl.enter({0, 0, 0}, 0.0, carview::PhotoLimits::from_settings(false, false));
  ctrl.effects().focus_distance = 10.0f;
  ctrl.select_row(carview::PhotoModeController::kHideCar);  // bottom row (index 14)
  check(ctrl.scroll_top() > 0, "Selecting row 14 advances Photo Mode scroll_top");

  carview::ui::List list720;
  ctrl.build_hud(list720, 1280.0f, 720.0f);
  float max_row_y1 = 0.0f;
  int row_hits = 0;
  for (const auto& hz : list720.hits()) {
    if (hz.group == carview::ui::kHitRow) {
      ++row_hits;
      if (hz.y1 > max_row_y1) max_row_y1 = hz.y1;
    }
  }
  check(row_hits == vis, "Photo Mode emits exact visible slice of effect row hit zones");
  check(max_row_y1 > 100.0f && max_row_y1 <= 620.0f,
        "Scrolled Photo Mode sliders never collide with bottom button bar at 720p");

  // R3-UI-07: Photo Mode Focus Distance respects Metric (m) vs Imperial (ft).
  ctrl.set_metric_units(false);
  check(!ctrl.metric_units(), "PhotoModeController stores imperial units flag");
  ctrl.select_row(carview::PhotoModeController::kFocusDistance);
  carview::ui::List imp_list;
  ctrl.build_hud(imp_list, 1280.0f, 720.0f);
  check(!imp_list.empty(), "Imperial Photo Mode HUD builds cleanly");

  // R3-UI-02 & R3-UI-06: GlyphSet switching (Xbox / PlayStation / Keyboard) & SettingsPage -> ControllerDiagramParams.
  carview::ui4::set_glyph_set(carview::ui4::GlyphSet::kKeyboard);
  check(carview::ui4::glyph_set() == carview::ui4::GlyphSet::kKeyboard, "GlyphSet switches to Keyboard");
  check(!carview::ui4::glyph_label_for("A", carview::ui4::GlyphSet::kKeyboard).empty(), "Keyboard glyph label non-empty");
  carview::ui4::set_glyph_set(carview::ui4::GlyphSet::kPlayStation);
  check(carview::ui4::glyph_set() == carview::ui4::GlyphSet::kPlayStation, "GlyphSet switches to PlayStation");
  carview::ui4::set_glyph_set(carview::ui4::GlyphSet::kXbox);

  carview::SettingsPage sp;
  sp.load({"--controller-layout", "1", "--switch-handbrake-clutch"});
  sp.open();
  sp.select_tab(int(carview::SettingsPage::Tab::kControls));
  carview::ui4::TiltedBladeSpec bspec;
  sp.fill_controller_diagram(bspec.controller_diagram);
  check(bspec.controller_diagram.enabled && bspec.controller_diagram.layout_id == 1 &&
            bspec.controller_diagram.swap_handbrake_clutch,
        "SettingsPage::fill_controller_diagram populates ui4::ControllerDiagramParams directly");
}

void test_multi_game_photo_mode() {
  carview::MultiGamePhotoMode pm;
  check(!pm.active(), "MultiGamePhotoMode starts inactive");

  const std::array<float, 3> car_pos{10.0f, 5.0f, -20.0f};
  pm.enter(car_pos, 0.25f, 0.55f, 5.2f, 1.45f);
  check(pm.active(), "MultiGamePhotoMode activates on enter()");

  const auto init_pose = pm.evaluate_pose();
  const float init_dx = init_pose.eye[0] - init_pose.target[0];
  const float init_dy = init_pose.eye[1] - init_pose.target[1];
  const float init_dz = init_pose.eye[2] - init_pose.target[2];
  const float init_dist = std::sqrt(init_dx * init_dx + init_dy * init_dy + init_dz * init_dz);
  check(std::fabs(init_dist - 5.2f) < 0.05f, "enter() places eye at start_dist from target");
  check(std::fabs(init_pose.eye[1] - (car_pos[1] + 1.45f)) < 0.05f, "enter() places eye at car_pos.y + start_height");
  check(std::fabs(init_pose.fovy_deg - 42.0f) < 1e-4f, "default photo mode FOV is 42 deg");

  // Orbit yaw/pitch and dolly distance clamping.
  pm.orbit(1.2f, 10.0f);
  const auto high_pitch_pose = pm.evaluate_pose();
  check(high_pitch_pose.eye[1] > high_pitch_pose.target[1], "high positive pitch elevates eye above target");
  check(std::isfinite(high_pitch_pose.up[0]) && std::isfinite(high_pitch_pose.up[1]) &&
            std::isfinite(high_pitch_pose.up[2]),
        "high pitch clamp avoids gimbal lock");

  pm.orbit(0.0f, -10.0f);
  const auto low_pitch_pose = pm.evaluate_pose();
  check(low_pitch_pose.eye[1] >= car_pos[1] + carview::MultiGamePhotoMode::kGroundClearanceM - 1e-4f,
        "negative pitch never drops eye below ground_floor_y + 0.25m");

  pm.dolly(-100.0f);
  const auto near_pose = pm.evaluate_pose();
  const float near_d = std::sqrt((near_pose.eye[0] - near_pose.target[0]) * (near_pose.eye[0] - near_pose.target[0]) +
                                 (near_pose.eye[1] - near_pose.target[1]) * (near_pose.eye[1] - near_pose.target[1]) +
                                 (near_pose.eye[2] - near_pose.target[2]) * (near_pose.eye[2] - near_pose.target[2]));
  check(near_d >= carview::MultiGamePhotoMode::kMinDistanceM - 0.05f &&
            near_d <= carview::MultiGamePhotoMode::kMinDistanceM + 0.5f,
        "dolly clamps minimum distance cleanly");

  pm.dolly(500.0f);
  const auto far_pose = pm.evaluate_pose();
  const float far_d = std::hypot(far_pose.eye[0] - far_pose.target[0], far_pose.eye[2] - far_pose.target[2]);
  check(far_d <= carview::MultiGamePhotoMode::kMaxDistanceM + 0.05f && far_d > 15.0f,
        "dolly clamps maximum distance cleanly");

  // Pan clamping (+/- 8m around car and ground_floor_y + 0.25m floor).
  pm.enter(car_pos, 0.0f, 0.0f, 5.2f, 1.45f);
  pm.pan_local(50.0f, 50.0f, 50.0f);
  const auto pan_max = pm.evaluate_pose();
  const float pan_horiz = std::hypot(pan_max.target[0] - car_pos[0], pan_max.target[2] - car_pos[2]);
  check(pan_horiz <= carview::MultiGamePhotoMode::kMaxPanRadiusM + 1e-3f && pan_horiz >= 7.99f,
        "pan_local clamps horizontal focus offset within 8m of car");
  check(pan_max.target[1] <= car_pos[1] + carview::MultiGamePhotoMode::kMaxPanRadiusM + 1e-3f,
        "pan_local clamps upward focus offset within 8m of car");

  pm.pan_local(0.0f, 0.0f, -100.0f);
  const auto pan_min = pm.evaluate_pose();
  check(pan_min.target[1] >= car_pos[1] + carview::MultiGamePhotoMode::kGroundClearanceM - 1e-4f,
        "pan_local clamps downward focus offset above ground_floor_y + 0.25m");

  pm.set_ground_floor_y(9.0f);
  const auto raised_ground_pose = pm.evaluate_pose();
  check(raised_ground_pose.target[1] >= 9.249f && raised_ground_pose.eye[1] >= 9.249f,
        "set_ground_floor_y clamps both target and eye above ground_y + 0.25m");

  // FOV, exposure, vignette, and Dutch tilt roll clamping + orthonormal rolled up vector.
  pm.enter({0.0f, 0.0f, 0.0f}, 0.0f, 0.0f, 5.0f, 0.80f);
  pm.adjust_fov(-100.0f);
  check(std::fabs(pm.settings().fov_deg - 22.0f) < 1e-4f, "adjust_fov clamps min to 22 deg");
  pm.adjust_fov(200.0f);
  check(std::fabs(pm.settings().fov_deg - 85.0f) < 1e-4f, "adjust_fov clamps max to 85 deg");
  pm.adjust_fov(-43.0f);

  pm.adjust_exposure(10.0f);
  check(std::fabs(pm.settings().exposure_ev - 2.0f) < 1e-4f, "adjust_exposure clamps max to +2.0 EV");
  pm.adjust_exposure(-10.0f);
  check(std::fabs(pm.settings().exposure_ev - (-2.0f)) < 1e-4f, "adjust_exposure clamps min to -2.0 EV");

  pm.adjust_vignette(5.0f);
  check(std::fabs(pm.settings().vignette - 1.0f) < 1e-4f, "adjust_vignette clamps max to 1.0");
  pm.adjust_vignette(-5.0f);
  check(std::fabs(pm.settings().vignette - 0.0f) < 1e-4f, "adjust_vignette clamps min to 0.0");

  pm.adjust_roll(90.0f);
  check(std::fabs(pm.settings().roll_deg - 35.0f) < 1e-4f, "adjust_roll clamps max to +35 deg");
  pm.adjust_roll(-200.0f);
  check(std::fabs(pm.settings().roll_deg - (-35.0f)) < 1e-4f, "adjust_roll clamps min to -35 deg");

  // Verify Dutch tilt rotates `up` around the view axis by exact roll_deg.
  pm.settings_mut().roll_deg = 0.0f;
  const auto level_pose = pm.evaluate_pose();
  check(std::fabs(level_pose.up[0]) < 1e-4f && std::fabs(level_pose.up[1] - 1.0f) < 1e-4f &&
            std::fabs(level_pose.up[2]) < 1e-4f,
        "level horizontal shot at roll=0 yields up=(0,1,0)");

  pm.settings_mut().roll_deg = 25.0f;
  const auto roll_pos = pm.evaluate_pose();
  pm.settings_mut().roll_deg = -25.0f;
  const auto roll_neg = pm.evaluate_pose();
  const auto check_roll_pose = [&](const carview::PhotoCameraPose& pose, float expected_deg, const char* label) {
    const float fx = pose.target[0] - pose.eye[0];
    const float fy = pose.target[1] - pose.eye[1];
    const float fz = pose.target[2] - pose.eye[2];
    const float flen = std::sqrt(fx * fx + fy * fy + fz * fz);
    const float fwd[3] = {fx / flen, fy / flen, fz / flen};
    const float ulen = std::sqrt(pose.up[0] * pose.up[0] + pose.up[1] * pose.up[1] + pose.up[2] * pose.up[2]);
    const float dot_uf = pose.up[0] * fwd[0] + pose.up[1] * fwd[1] + pose.up[2] * fwd[2];
    const float expected_cos = std::cos(std::fabs(expected_deg) * 3.14159265358979323846f / 180.0f);
    check(std::fabs(ulen - 1.0f) < 1e-4f, label);
    check(std::fabs(dot_uf) < 1e-4f, "Dutch tilt up vector stays orthogonal to view axis");
    check(std::fabs(pose.up[1] - expected_cos) < 1e-3f, "Dutch tilt up.y matches cos(roll_deg)");
  };
  check_roll_pose(roll_pos, 25.0f, "positive Dutch tilt up vector is unit length");
  check_roll_pose(roll_neg, -25.0f, "negative Dutch tilt up vector is unit length");
  check(roll_pos.up[0] > 0.35f && roll_neg.up[0] < -0.35f &&
            std::fabs(roll_pos.up[0] + roll_neg.up[0]) < 1e-4f,
        "opposite Dutch tilt angles tilt camera up vector symmetrically");

  // All 5 filter presets, cycling wraparound, framing preservation, and status summary.
  pm.settings_mut().fov_deg = 36.0f;
  pm.settings_mut().roll_deg = 12.0f;
  std::set<std::string> preset_names;
  for (int i = 0; i < 5; ++i) {
    const auto preset = static_cast<carview::PhotoFilterPreset>(i);
    pm.apply_preset(preset);
    check(pm.settings().preset == preset, "apply_preset updates active preset enum");
    check(std::fabs(pm.settings().fov_deg - 36.0f) < 1e-4f && std::fabs(pm.settings().roll_deg - 12.0f) < 1e-4f,
          "apply_preset preserves user FOV and Dutch roll framing");
    const std::string name = carview::photo_filter_preset_name(preset);
    check(!name.empty(), "photo_filter_preset_name returns non-empty label");
    preset_names.insert(name);
    const std::string summary = pm.status_summary();
    check(summary.find("PHOTO MODE") != std::string::npos && summary.find(name) != std::string::npos &&
              summary.find("EV") != std::string::npos && summary.find("ROLL") != std::string::npos,
          "status_summary formats preset and camera metrics");
  }
  check(preset_names.size() == 5, "all 5 PhotoFilterPreset names are distinct");

  pm.apply_preset(carview::PhotoFilterPreset::kMotorsportEditorial);
  check(pm.settings().contrast > 1.1f && pm.settings().vignette > 0.25f, "MotorsportEditorial raises contrast & vignette");
  pm.apply_preset(carview::PhotoFilterPreset::kGoldenWarm);
  check(pm.settings().saturation > 1.15f && pm.settings().sepia > 0.15f, "GoldenWarm boosts warmth & saturation");
  pm.apply_preset(carview::PhotoFilterPreset::kNoirSepia);
  check(pm.settings().sepia > 0.7f && pm.settings().saturation < 0.3f && pm.settings().vignette > 0.45f,
        "NoirSepia configures heavy sepia, low saturation, strong vignette");
  pm.apply_preset(carview::PhotoFilterPreset::kHighContrast);
  check(pm.settings().contrast > 1.35f && pm.settings().sepia < 0.01f, "HighContrast maximizes contrast cleanly");

  pm.apply_preset(carview::PhotoFilterPreset::kNatural);
  pm.cycle_preset(-1);
  check(pm.settings().preset == carview::PhotoFilterPreset::kHighContrast, "cycle_preset(-1) wraps to kHighContrast");
  pm.cycle_preset(+1);
  check(pm.settings().preset == carview::PhotoFilterPreset::kNatural, "cycle_preset(+1) wraps back to kNatural");

  // Deterministic RGBA post-grade filter: null/zero guards, identity, exposure, contrast, saturation, sepia, vignette.
  carview::PhotoCameraSettings neutral{};
  neutral.exposure_ev = 0.0f;
  neutral.contrast = 1.0f;
  neutral.saturation = 1.0f;
  neutral.sepia = 0.0f;
  neutral.vignette = 0.0f;
  carview::MultiGamePhotoMode::apply_photo_grade_rgba(nullptr, 16, 16, neutral);
  std::vector<uint8_t> dummy(16, 100);
  carview::MultiGamePhotoMode::apply_photo_grade_rgba(dummy.data(), 0, 4, neutral);
  carview::MultiGamePhotoMode::apply_photo_grade_rgba(dummy.data(), 4, 0, neutral);
  check(dummy[0] == 100, "zero-dimension RGBA grade is a safe no-op");

  std::vector<uint8_t> ramp(256u * 4u, 0u);
  for (uint32_t i = 0; i < 256u; ++i) {
    ramp[i * 4 + 0] = static_cast<uint8_t>(i);
    ramp[i * 4 + 1] = static_cast<uint8_t>(255u - i);
    ramp[i * 4 + 2] = static_cast<uint8_t>((i * 3u) & 255u);
    ramp[i * 4 + 3] = 42u;
  }
  const std::vector<uint8_t> ramp_orig = ramp;
  carview::MultiGamePhotoMode::apply_photo_grade_rgba(ramp.data(), 16u, 16u, neutral);
  bool neutral_exact = true;
  bool alpha_opaque = true;
  for (size_t i = 0; i < 256u; ++i) {
    if (ramp[i * 4 + 0] != ramp_orig[i * 4 + 0] || ramp[i * 4 + 1] != ramp_orig[i * 4 + 1] ||
        ramp[i * 4 + 2] != ramp_orig[i * 4 + 2]) {
      neutral_exact = false;
    }
    if (ramp[i * 4 + 3] != 255u) alpha_opaque = false;
  }
  check(neutral_exact, "neutral grade preserves RGB bit-for-bit");
  check(alpha_opaque, "RGBA grade preserves opaque alpha=255");

  // Exposure (+1 EV doubles mid-tone; -1 EV halves mid-tone; +2 EV clamps cleanly at 255).
  {
    uint8_t px_up[4] = {100, 100, 100, 255};
    auto s_up = neutral;
    s_up.exposure_ev = 1.0f;
    carview::MultiGamePhotoMode::apply_photo_grade_rgba(px_up, 1, 1, s_up);
    check(px_up[0] >= 198 && px_up[0] <= 202, "+1.0 EV roughly doubles mid-tone luminance");

    uint8_t px_dn[4] = {100, 100, 100, 255};
    auto s_dn = neutral;
    s_dn.exposure_ev = -1.0f;
    carview::MultiGamePhotoMode::apply_photo_grade_rgba(px_dn, 1, 1, s_dn);
    check(px_dn[0] >= 48 && px_dn[0] <= 52, "-1.0 EV roughly halves mid-tone luminance");

    uint8_t px_clip[4] = {200, 200, 200, 255};
    auto s_clip = neutral;
    s_clip.exposure_ev = 2.0f;
    carview::MultiGamePhotoMode::apply_photo_grade_rgba(px_clip, 1, 1, s_clip);
    check(px_clip[0] == 255 && px_clip[1] == 255 && px_clip[2] == 255 && px_clip[3] == 255,
          "+2.0 EV clamps highlights cleanly to 255");
  }

  // Contrast expands around mid-gray (0.5).
  {
    uint8_t px[8] = {70, 70, 70, 255, 190, 190, 190, 255};
    auto s_con = neutral;
    s_con.contrast = 1.5f;
    carview::MultiGamePhotoMode::apply_photo_grade_rgba(px, 2, 1, s_con);
    check(px[0] < 60 && px[4] > 205, "contrast > 1.0 darkens shadows and brightens highlights around 0.5 pivot");
  }

  // Saturation = 0 desaturates to monochrome; sepia warms gray into R > G > B.
  {
    uint8_t px_bw[4] = {220, 60, 40, 255};
    auto s_bw = neutral;
    s_bw.saturation = 0.0f;
    carview::MultiGamePhotoMode::apply_photo_grade_rgba(px_bw, 1, 1, s_bw);
    check(px_bw[0] == px_bw[1] && px_bw[1] == px_bw[2], "saturation=0 converts RGB to monochrome luma");

    uint8_t px_sepia[4] = {140, 140, 140, 255};
    auto s_sep = neutral;
    s_sep.sepia = 1.0f;
    carview::MultiGamePhotoMode::apply_photo_grade_rgba(px_sepia, 1, 1, s_sep);
    check(px_sepia[0] > px_sepia[1] && px_sepia[1] > px_sepia[2], "sepia matrix warms neutral gray (R > G > B)");
  }

  // Radial vignette darkens corners smoothly relative to center and is symmetric & deterministic.
  {
    constexpr uint32_t W = 32, H = 32;
    std::vector<uint8_t> img_a(size_t(W) * H * 4u, 200u);
    for (size_t i = 3; i < img_a.size(); i += 4) img_a[i] = 255u;
    std::vector<uint8_t> img_b = img_a;

    auto s_vig = neutral;
    s_vig.vignette = 0.85f;
    carview::MultiGamePhotoMode::apply_photo_grade_rgba(img_a.data(), W, H, s_vig);
    carview::MultiGamePhotoMode::apply_photo_grade_rgba(img_b.data(), W, H, s_vig);
    check(img_a == img_b, "apply_photo_grade_rgba is bit-for-bit deterministic");

    const uint8_t center_r = img_a[(size_t(H / 2) * W + (W / 2)) * 4u];
    const uint8_t tl_r = img_a[0];
    const uint8_t tr_r = img_a[(W - 1u) * 4u];
    const uint8_t bl_r = img_a[(size_t(H - 1u) * W) * 4u];
    const uint8_t br_r = img_a[(size_t(H - 1u) * W + (W - 1u)) * 4u];
    check(center_r >= 198 && tl_r < 110, "radial vignette keeps center bright while darkening corners");
    check(tl_r == tr_r && tl_r == bl_r && tl_r == br_r, "radial vignette is symmetric across all 4 corners");
  }

  pm.exit();
  check(!pm.active(), "MultiGamePhotoMode deactivates on exit()");
}

}  // namespace

int main() {
  test_limits_and_settings();
  test_camera_clamping_and_autofocus();
  test_effects_and_presets();
  test_supersample_accumulator();
  test_horizon_promo_and_save_roundtrip();
  test_png_write_and_hud_build();
  test_gallery_thumbnails_and_smooth_watermark();
  test_r3_photo_scroll_units_and_glyphs();
  test_multi_game_photo_mode();
  if (g_fails == 0) {
    std::printf("photo_mode_tests: all passed\n");
    return 0;
  }
  std::fprintf(stderr, "photo_mode_tests: %d failed\n", g_fails);
  return 1;
}
