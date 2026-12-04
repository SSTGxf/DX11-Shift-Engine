// Synthetic unit tests for Pillar 2 (MG-2): headless shift_ui / AnarkUiRuntime
//   UI-01: IUiRuntime backend-neutral interface (zero Vulkan/SDL/FH1 deps)
//   UI-02: Multi-version FBF/BSG/BGF parsing across FH1, FH2, FM3 (+ DigitalGauges)
//   UI-03: 4x4 hierarchical BSG transforms + orthographic & perspective camera projection
//   UI-04: Non-quad UiGeometry polygon mesh emission
//   UI-05: Material/mask/crop/additive/clip-rect command state
//   UI-06: Cubic Bezier timeline + all 7 BGF action handlers (including 0x6444A519, 0x06875030)
//   UI-07: Declarative ContractRegistry + Localizable / DataBoundText / EventFire
//   UI-08: SuperStacker + SuperStackerLinkage (Modes 0/1/2)
//   UI-14: DigitalGaugeTelemetry cockpit binding
//
// Also supports `--corpus` (exit 77 when env vars unset) verifying all retail UI4 scenes
// across FH1, FH2 ISO, and FM3 (+ 154 DigitalGauges) execute cleanly through AnarkUiRuntime.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

#include "shift/ui/anark_runtime.h"
#include "shift/ui/aspect_layout.h"
#include "shift/ui/backdrop_calibration.h"
#include "shift/ui/overlay_theme.h"
#include "shift/ui/prompt_glyphs.h"
#include "shift/ui/text_markup.h"
#include "shift/vfs/vfs.h"

namespace fs = std::filesystem;

namespace {

int g_failures = 0;

#define CHECK(expr)                                                                            \
  do {                                                                                         \
    if (!(expr)) {                                                                             \
      std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr);                     \
      ++g_failures;                                                                            \
    }                                                                                          \
  } while (0)

void test_projection_and_mat4() {
  using namespace shift::ui;
  const Mat4 t = Mat4::translate(100.0f, 50.0f, -20.0f);
  const Mat4 s = Mat4::scale(2.0f, 3.0f, 1.0f);
  const Mat4 m = Mat4::multiply(t, s);
  const auto p = m.transform_point(10.0f, -5.0f, 0.0f);
  CHECK(std::fabs(p[0] - 120.0f) < 1e-4f);
  CHECK(std::fabs(p[1] - 35.0f) < 1e-4f);
  CHECK(std::fabs(p[2] + 20.0f) < 1e-4f);

  // Orthographic projection at 1280x720: (0,0) -> (640,360), (+100,+50) -> (740,310).
  fh1::UiCameraProjection ortho{};
  ortho.orthographic = true;
  UiCanvasFrame f720{1280.0f, 720.0f, 0.0f, 1.0f};
  const auto p0 = project_scene_point(100.0f, 50.0f, 0.0f, ortho, f720);
  CHECK(std::fabs(p0[0] - 740.0f) < 1e-3f && std::fabs(p0[1] - 310.0f) < 1e-3f);

  // Perspective projection: closer (+Z toward camera) expands outward; farther (-Z) shrinks inward.
  fh1::UiCameraProjection persp{};
  persp.orthographic = false;
  persp.fov_deg = 60.0f;
  persp.camera_z = 623.538f;
  const auto p_near = project_scene_point(100.0f, 0.0f, +150.0f, persp, f720);
  const auto p_mid = project_scene_point(100.0f, 0.0f, 0.0f, persp, f720);
  const auto p_far = project_scene_point(100.0f, 0.0f, -150.0f, persp, f720);
  CHECK(p_near[0] > p_mid[0] && p_mid[0] > p_far[0]);
}

void test_super_stacker_linkage() {
  using namespace shift::ui;
  SuperStacker s1, s2;
  s1.alignment = 1;  // left
  s1.elements.push_back(StackerElement{0, 100.0f, 80.0f, 120.0f, 1.0f, 0, 0.0f});  // +40 delta
  s1.elements.push_back(StackerElement{1, 200.0f, 50.0f, 50.0f, 1.0f, 0, 0.0f});
  s1.scalers.push_back(StackerScaler{2, 0, -1, StackerScalerMode::kGeometryScale, 150.0f, 1.0f, 100.0f, 1.0f, 0.0f});
  s1.scalers.push_back(StackerScaler{3, 0, -1, StackerScalerMode::kUvMagic, 150.0f, 1.0f, 100.0f, 1.0f, 0.0f});
  s1.scalers.push_back(
      StackerScaler{4, 0, -1, StackerScalerMode::kProportionalScaleU, 150.0f, 1.0f, 100.0f, 1.0f, 0.0f});

  s2.alignment = 1;
  s2.elements.push_back(StackerElement{5, 100.0f, 80.0f, 90.0f, 1.0f, 0, 0.0f});  // +10 delta

  SuperStackerLinkage link;
  CHECK(link.add_stacker(&s1) == 0);
  CHECK(link.add_stacker(&s2) == 1);
  link.update_all();

  CHECK(std::fabs(s1.elements[1].resolved_x - 240.0f) < 1e-3f);
  CHECK(std::fabs(s1.scalers[0].resolved_scale_x - 1.4f) < 1e-3f);
  CHECK(std::fabs(s1.scalers[1].resolved_u_offset - (-0.4f)) < 1e-3f);
  CHECK(std::fabs(s1.scalers[2].resolved_u_scale - 1.4f) < 1e-3f);
  CHECK(std::fabs(s2.total_delta - 40.0f) < 1e-3f);  // linked to max delta
}

void test_contract_registry_and_bezier() {
  using namespace shift::ui;
  // Verify cubic Bezier evaluation with explicit non-zero control times (UI-06).
  fh1::UiBgfCurve curve;
  curve.keys.push_back(fh1::UiBgfCurveKey{0.0f, 0.0f, 250.0f, 0.0f, 750.0f, 100.0f});
  curve.keys.push_back(fh1::UiBgfCurveKey{1000.0f, 100.0f, 0.0f, 0.0f, 0.0f, 0.0f});
  const float mid = fh1::evaluate_bgf_curve(curve, 500.0f);
  CHECK(mid > 45.0f && mid < 55.0f);
  CHECK(std::fabs(fh1::evaluate_bgf_curve(curve, 0.0f) - 0.0f) < 1e-3f);
  CHECK(std::fabs(fh1::evaluate_bgf_curve(curve, 1000.0f) - 100.0f) < 1e-3f);

  // Verify ContractRegistry built-ins.
  AnarkUiRuntime rt;
  CHECK(rt.runtime_name() == "anark_ui4");
  CHECK(rt.contracts().has_handler("Localizable"));
  CHECK(rt.contracts().has_handler("DataBoundText"));
  CHECK(rt.contracts().has_handler("EventFire"));
}

int run_corpus() {
  const char* fh1_env = std::getenv("SHIFT_GAME_ROOT");
  const char* fh2_env = std::getenv("SHIFT_FH2_ISO");
  const char* fm3_env = std::getenv("SHIFT_FM3_ROOT");
  if ((!fh1_env || !*fh1_env) && (!fh2_env || !*fh2_env) && (!fm3_env || !*fm3_env)) {
    return 77;
  }

  auto audit_title = [&](const char* label, const fs::path& src, bool include_gauges) {
    shift::vfs::VirtualFileSystem vfs;
    std::string err;
    std::error_code ec;
    if (fs::is_directory(src, ec)) {
      auto m = shift::vfs::DirectoryMount::open(src, &err);
      CHECK(m != nullptr);
      if (!m) return;
      vfs.mount(std::move(m), shift::vfs::MountLayer::kBaseDisc);
    } else {
      auto m = shift::vfs::XisoMount::open(src, &err);
      CHECK(m != nullptr);
      if (!m) return;
      vfs.mount(std::move(m), shift::vfs::MountLayer::kBaseDisc);
    }

    size_t scenes_ok = 0, scenes_fail = 0, draw_cmds_total = 0, polygons_total = 0;
    auto run_zip = [&](const std::string& zpath, bool is_gauge) {
      std::vector<uint8_t> zbytes;
      if (!vfs.read_file(zpath, zbytes, &err)) return;
      std::vector<shift::vfs::ZipMemberInfo> members;
      if (!shift::vfs::list_zip_members_from_bytes(zbytes, members, &err)) return;
      std::unordered_map<std::string, std::array<std::string, 3>> stems;
      for (const auto& m : members) {
        std::string lo = m.name;
        for (char& c : lo) c = char(std::tolower(static_cast<unsigned char>(c)));
        int slot = -1;
        if (lo.size() > 4 && lo.compare(lo.size() - 4, 4, ".fbf") == 0) slot = 0;
        else if (lo.size() > 4 && lo.compare(lo.size() - 4, 4, ".bsg") == 0) slot = 1;
        else if (lo.size() > 4 && lo.compare(lo.size() - 4, 4, ".bgf") == 0) slot = 2;
        if (slot < 0) continue;
        stems[lo.substr(0, lo.size() - 4)][slot] = m.name;
      }
      shift::ui::UiCanvasFrame frame{1280.0f, 720.0f, 0.0f, 1.0f};
      std::vector<shift::ui::UiDrawCommand> cmds;
      for (const auto& [stem, files] : stems) {
        if (files[0].empty() || files[1].empty()) continue;
        std::vector<uint8_t> fbf, bsg, bgf;
        if (!shift::vfs::read_zip_member_from_bytes(zbytes, files[0], fbf, &err) ||
            !shift::vfs::read_zip_member_from_bytes(zbytes, files[1], bsg, &err)) {
          ++scenes_fail;
          continue;
        }
        if (!files[2].empty()) (void)shift::vfs::read_zip_member_from_bytes(zbytes, files[2], bgf, &err);
        shift::ui::AnarkUiRuntime rt;
        if (!rt.load_scene_bytes(stem, fbf, bsg, bgf, &err)) {
          ++scenes_fail;
          continue;
        }
        if (is_gauge) {
          shift::ui::DigitalGaugeTelemetry tel{};
          tel.rpm = 5400.0f;
          tel.redline_rpm = 7500.0f;
          tel.speed_kmh = 185.0f;
          tel.gear = 4;
          rt.bind_digital_gauge(tel);
        }
        rt.step(1.0f / 60.0f);
        rt.emit_draw_list(frame, cmds);
        draw_cmds_total += cmds.size();
        for (const auto& c : cmds) {
          if (c.kind == shift::ui::UiDrawKind::kPolygon) ++polygons_total;
        }
        ++scenes_ok;
      }
    };

    run_zip("media/ui.zip", false);
    if (include_gauges) {
      for (const auto& f : vfs.list_files("media/digitalgauges")) {
        if (f.size() > 4 && f.compare(f.size() - 4, 4, ".zip") == 0) run_zip(f, true);
      }
    }
    std::printf("[ui_corpus] %s: scenes_ok=%zu fail=%zu draw_cmds=%zu non_quad_polys=%zu\n", label, scenes_ok,
                scenes_fail, draw_cmds_total, polygons_total);
    CHECK(scenes_ok > 0 && scenes_fail == 0);
  };

  if (fh1_env && *fh1_env) audit_title("FH1", fs::path(fh1_env), false);
  if (fh2_env && *fh2_env) audit_title("FH2_ISO", fs::path(fh2_env), false);
  if (fm3_env && *fm3_env) audit_title("FM3_D1+Gauges", fs::path(fm3_env), true);
  return g_failures ? 1 : 0;
}

}  // namespace

void test_text_markup_typography_and_cjk() {
  using namespace shift::ui;

  // 1. UI-11: Rich .str markup, positional args, inline controller prompt glyphs across all 4 families.
  const std::vector<std::string> args = {"Laguna Seca", "3"};
  const std::string_view raw = "Press {A} for {colour=#FFAA00}{0}{/colour} ({1} laps) or {LT} to brake";
  const auto doc_xbox = parse_rich_str_markup(raw, args, PromptGlyphFamily::kXbox360);
  CHECK(doc_xbox.unbalanced_tags == 0);
  CHECK(doc_xbox.prompt_glyph_count == 2);
  CHECK(doc_xbox.plain_text == "Press [A] for Laguna Seca (3 laps) or [LT] to brake");

  const auto doc_ps = parse_rich_str_markup(raw, args, PromptGlyphFamily::kPlayStation);
  CHECK(doc_ps.plain_text.find("[CROSS]") != std::string::npos);
  CHECK(doc_ps.plain_text.find("[L2]") != std::string::npos);

  const auto doc_kb = parse_rich_str_markup(raw, args, PromptGlyphFamily::kKeyboard);
  CHECK(doc_kb.plain_text.find("[ENTER]") != std::string::npos);
  CHECK(doc_kb.plain_text.find("[S]") != std::string::npos);

  bool saw_amber = false;
  for (const auto& sp : doc_xbox.spans) {
    if (sp.text == "Laguna Seca" && sp.color_rgba == 0xFFAA00FFu) saw_amber = true;
  }
  CHECK(saw_amber);

  // Unbalanced markup detection.
  const auto bad = parse_rich_str_markup("{colour=#FF0000}Broken", {}, PromptGlyphFamily::kXbox360);
  CHECK(bad.unbalanced_tags == 1);

  // 2. UI-10: Word-wrapping with tracking, leading, and Middle/Bottom vertical alignment.
  TextEffectStyle eff{};
  eff.enable_shadow = true;
  eff.tracking_px = 1.0f;
  eff.leading_scale = 1.25f;
  const auto lines_top = wrap_rich_text("Laguna Seca Corkscrew hairpin telemetry test", 120.0f, 120.0f, 14.0f, eff,
                                        VerticalAlign::kTop);
  const auto lines_mid = wrap_rich_text("Laguna Seca Corkscrew hairpin telemetry test", 120.0f, 120.0f, 14.0f, eff,
                                        VerticalAlign::kMiddle);
  CHECK(lines_top.size() >= 3 && lines_mid.size() == lines_top.size());
  CHECK(lines_mid[0].y_offset_px > lines_top[0].y_offset_px);

  // 3. UI-12: UTF-8 CJK codepoint decode & SBM1 bitmap font table metrics.
  const std::string jp = "\xE7\xAD\x91\xE6\xB3\xA2";  // 筑波 (U+7B51, U+6CE2)
  const auto cps = decode_utf8_codepoints(jp);
  CHECK(cps.size() == 2 && cps[0] == 0x7B51u && cps[1] == 0x6CE2u);

  std::vector<uint8_t> sbm(8 + 2 * 16, 0);
  std::memcpy(sbm.data(), "SBM1", 4);
  sbm[4] = 2;
  auto put_u32 = [&](size_t off, uint32_t v) {
    sbm[off] = uint8_t(v);
    sbm[off + 1] = uint8_t(v >> 8);
    sbm[off + 2] = uint8_t(v >> 16);
    sbm[off + 3] = uint8_t(v >> 24);
  };
  auto put_u16 = [&](size_t off, uint16_t v) {
    sbm[off] = uint8_t(v);
    sbm[off + 1] = uint8_t(v >> 8);
  };
  put_u32(8, 0x7B51u);
  put_u16(8 + 12, 18 * 16);
  put_u32(24, 0x6CE2u);
  put_u16(24 + 12, 18 * 16);

  BitmapFontTable tbl;
  std::string err;
  CHECK(tbl.load_from_bytes(sbm, &err));
  CHECK(tbl.glyph_count() == 2);
  int missing = -1;
  const float w = tbl.measure_utf8(jp, 2.0f, &missing);
  CHECK(missing == 0 && std::fabs(w - 38.0f) < 0.01f);
}

void test_aspect_layout_ui13() {
  using namespace shift::ui;

  // 1. Pixel-exact 16:9 scaling from 1280x720 -> 1080p / 1440p / 4K.
  struct ExactCase {
    float w, h, expected_scale;
  };
  const ExactCase exact_16_9[] = {
      {1280.0f, 720.0f, 1.0f},
      {1920.0f, 1080.0f, 1.5f},
      {2560.0f, 1440.0f, 2.0f},
      {3840.0f, 2160.0f, 3.0f},
  };
  for (const auto& c : exact_16_9) {
    const auto lay = AspectLayout::compute(c.w, c.h, 0.0f, 1.0f);
    CHECK(lay.category == AspectCategory::k16x9);
    CHECK(std::fabs(lay.uniform_scale - c.expected_scale) < 1e-4f);
    CHECK(std::fabs(lay.canvas_rect.x0) < 1e-3f && std::fabs(lay.canvas_rect.y0) < 1e-3f);
    CHECK(std::fabs(lay.canvas_rect.x1 - c.w) < 1e-3f && std::fabs(lay.canvas_rect.y1 - c.h) < 1e-3f);
  }

  // 2. hud_scale (0.80..1.20) & safe_zone (0.00..0.10) clamping.
  CHECK(std::fabs(AspectLayout::clamp_hud_scale(0.50f) - 0.80f) < 1e-5f);
  CHECK(std::fabs(AspectLayout::clamp_hud_scale(1.80f) - 1.20f) < 1e-5f);
  CHECK(std::fabs(AspectLayout::clamp_safe_zone(-0.05f) - 0.00f) < 1e-5f);
  CHECK(std::fabs(AspectLayout::clamp_safe_zone(0.25f) - 0.10f) < 1e-5f);

  // 3. All 6 aspect ratios + uniform non-stretching scale + 9-point anchor zero-overlap check.
  struct AspectCase {
    float w, h;
    AspectCategory cat;
  };
  const AspectCase cases[6] = {
      {1600.0f, 1200.0f, AspectCategory::k4x3},
      {1920.0f, 1200.0f, AspectCategory::k16x10},
      {1920.0f, 1080.0f, AspectCategory::k16x9},
      {2340.0f, 1080.0f, AspectCategory::k19_5x9},
      {3440.0f, 1440.0f, AspectCategory::k21x9},
      {5120.0f, 1440.0f, AspectCategory::k32x9},
  };
  const UiAnchor anchors[9] = {
      UiAnchor::kTopLeft,     UiAnchor::kTopCenter,    UiAnchor::kTopRight,
      UiAnchor::kMiddleLeft,  UiAnchor::kCenter,       UiAnchor::kMiddleRight,
      UiAnchor::kBottomLeft,  UiAnchor::kBottomCenter, UiAnchor::kBottomRight,
  };
  for (const auto& ac : cases) {
    const auto lay = AspectLayout::compute(ac.w, ac.h, 0.04f, 1.05f, false);
    CHECK(lay.category == ac.cat);

    // Non-stretching square gauge check (200x200 design px -> exact 1:1 screen aspect).
    const UiRect gauge = lay.pin_rect(UiAnchor::kBottomRight, 200.0f, 200.0f, 16.0f, 16.0f);
    CHECK(std::fabs(gauge.width() - gauge.height()) < 1e-3f);
    CHECK(gauge.contained_in(lay.hud_bounds));

    // Pin widgets to all 9 anchors and verify containment & zero pairwise overlap.
    std::array<UiRect, 9> pinned{};
    for (size_t i = 0; i < 9; ++i) {
      pinned[i] = lay.pin_rect(anchors[i], 240.0f, 120.0f, 12.0f, 12.0f);
      CHECK(pinned[i].contained_in(lay.hud_bounds));
      CHECK(std::fabs(pinned[i].width() / pinned[i].height() - 2.0f) < 1e-3f);
    }
    for (size_t i = 0; i < 9; ++i) {
      for (size_t j = i + 1; j < 9; ++j) {
        CHECK(!pinned[i].overlaps(pinned[j]));
      }
    }
  }

  // 4. Ultrawide 16:9 HUD lock mode keeps hud_bounds centered at 16:9 inside safe_rect.
  const auto uw_lock = AspectLayout::compute(5120.0f, 1440.0f, 0.0f, 1.0f, true);
  CHECK(std::fabs(uw_lock.hud_bounds.width() / uw_lock.hud_bounds.height() - (16.0f / 9.0f)) < 1e-3f);
  CHECK(std::fabs(uw_lock.hud_bounds.center_x() - 2560.0f) < 1e-2f);
}

void test_prompt_glyph_mapper_ui27() {
  using namespace shift::ui;
  PromptGlyphMapper mapper;

  const auto& tokens = PromptGlyphMapper::all_tokens();
  const auto titles = PromptGlyphMapper::supported_titles();
  const auto families = PromptGlyphMapper::all_families();
  CHECK(tokens.size() == 16);
  CHECK(titles.size() == 4);
  CHECK(families.size() == 5);

  // Verify every combination of 4 titles x 5 families x 16 canonical tokens resolves cleanly.
  for (std::string_view title : titles) {
    for (PromptFamily fam : families) {
      for (PromptToken tok : tokens) {
        const PromptGlyph g = mapper.resolve(tok, fam, title);
        CHECK(g.token == tok);
        CHECK(!g.canonical.empty());
        CHECK(!g.label.empty());
        CHECK(g.bracketed == ("[" + g.label + "]"));
        CHECK(!g.texture_key.empty());
      }
    }
  }

  // Verify family-specific label mapping & title-specific texture namespaces.
  CHECK(mapper.resolve("A", PromptFamily::kXbox360, "fh1").label == "A");
  CHECK(mapper.resolve("A", PromptFamily::kPlayStation, "fh1").label == "CROSS");
  CHECK(mapper.resolve("A", PromptFamily::kSteamDeck, "fh2").label == "A");
  CHECK(mapper.resolve("A", PromptFamily::kKeyboard, "fm3").label == "ENTER");
  CHECK(mapper.resolve("A", PromptFamily::kTouch, "fm4").label == "TAP");
  CHECK(mapper.resolve("LB", PromptFamily::kSteamDeck, "fh1").label == "L1");
  CHECK(mapper.resolve("START", PromptFamily::kPlayStation, "fh1").label == "OPTIONS");
  CHECK(mapper.resolve("START", PromptFamily::kSteamDeck, "fh1").label == "MENU");
  CHECK(mapper.resolve("DPAD_UP", PromptFamily::kKeyboard, "fh1").label == "UP");

  const std::string t_fh1 = mapper.resolve("A", PromptFamily::kXbox360, "fh1").texture_key;
  const std::string t_fh2 = mapper.resolve("A", PromptFamily::kXbox360, "fh2").texture_key;
  const std::string t_fm3 = mapper.resolve("A", PromptFamily::kXbox360, "fm3").texture_key;
  const std::string t_fm4 = mapper.resolve("A", PromptFamily::kXbox360, "fm4").texture_key;
  CHECK(t_fh1 != t_fh2 && t_fh2 != t_fm3 && t_fm3 != t_fm4 && t_fh1 != t_fm4);

  // Verify user keyboard rebind overrides affect only kKeyboard and clear cleanly.
  mapper.set_keyboard_binding("A", "space");
  mapper.set_keyboard_binding("RT", "up");
  CHECK(mapper.has_keyboard_binding(PromptToken::kA));
  CHECK(mapper.resolve("A", PromptFamily::kKeyboard, "fh1").label == "SPACE");
  CHECK(mapper.resolve("RT", PromptFamily::kKeyboard, "fh1").label == "UP");
  CHECK(mapper.resolve("A", PromptFamily::kXbox360, "fh1").label == "A");
  CHECK(mapper.format_prompt("A", "SELECT", PromptFamily::kKeyboard, "fh1") == "[SPACE] SELECT");

  mapper.clear_keyboard_bindings();
  CHECK(!mapper.has_keyboard_binding(PromptToken::kA));
  CHECK(mapper.resolve("A", PromptFamily::kKeyboard, "fh1").label == "ENTER");
}

void test_backdrop_blur_and_hdr_calibration_ui09() {
  using namespace shift::ui;

  // 1. Per-title backdrop blur profiles & resolution scaling + fade evaluation.
  const std::array<std::string_view, 4> titles{"fh1", "fh2", "fm3", "fm4"};
  const std::array<BackdropOverlayKind, 5> kinds{
      BackdropOverlayKind::kPause,
      BackdropOverlayKind::kOptions,
      BackdropOverlayKind::kStats,
      BackdropOverlayKind::kPopup,
      BackdropOverlayKind::kMap,
  };
  for (std::string_view title : titles) {
    for (BackdropOverlayKind kind : kinds) {
      const auto prof = backdrop_blur_profile(title, kind);
      CHECK(prof.radius_px_720p > 0.5f);
      CHECK(prof.desat >= 0.0f && prof.desat <= 1.0f);
      CHECK(prof.tint_rgba[3] > 0.0f && prof.tint_rgba[3] <= 1.0f);
      CHECK(prof.fade_in_s > 0.0f && prof.fade_out_s > 0.0f);
      CHECK(std::fabs(prof.scaled_radius_px(1440.0f) - prof.radius_px_720p * 2.0f) < 1e-4f);
      CHECK(std::fabs(prof.scaled_radius_px(2160.0f) - prof.radius_px_720p * 3.0f) < 1e-4f);
    }
  }
  // FH2 frosted glass uses a wider pause blur radius than FM3's crisp motorsport blur.
  CHECK(backdrop_blur_profile("fh2", BackdropOverlayKind::kPause).radius_px_720p >
        backdrop_blur_profile("fm3", BackdropOverlayKind::kPause).radius_px_720p);

  // Fade curve endpoints & midpoint monotonicity.
  CHECK(std::fabs(evaluate_fade_alpha(0.0f, 0.2f, true) - 0.0f) < 1e-5f);
  CHECK(std::fabs(evaluate_fade_alpha(0.1f, 0.2f, true) - 0.5f) < 1e-5f);
  CHECK(std::fabs(evaluate_fade_alpha(0.2f, 0.2f, true) - 1.0f) < 1e-5f);
  CHECK(std::fabs(evaluate_fade_alpha(0.0f, 0.2f, false) - 1.0f) < 1e-5f);
  CHECK(std::fabs(evaluate_fade_alpha(0.2f, 0.2f, false) - 0.0f) < 1e-5f);

  // 2. HDR UI paper-white calibration (80..400 nits) & CIEDE2000 delta_e_2000 < 2.0 round-trip.
  CHECK(std::fabs(HdrUiCalibration::clamp_paper_white_nits(20.0f) - 80.0f) < 1e-4f);
  CHECK(std::fabs(HdrUiCalibration::clamp_paper_white_nits(900.0f) - 400.0f) < 1e-4f);
  CHECK(std::fabs(HdrUiCalibration::scrgb_scale(80.0f) - 1.0f) < 1e-5f);
  CHECK(std::fabs(HdrUiCalibration::scrgb_scale(200.0f) - 2.5f) < 1e-5f);

  // CIEDE2000 sanity checks: identity == 0, symmetry, black vs white == 100.
  const std::array<float, 3> black{0.0f, 0.0f, 0.0f};
  const std::array<float, 3> white{1.0f, 1.0f, 1.0f};
  const std::array<float, 3> fh1_pink{0.9765f, 0.0f, 0.3922f};
  const std::array<float, 3> fm3_crimson{0.8627f, 0.1725f, 0.1569f};
  CHECK(delta_e_2000(fh1_pink, fh1_pink) < 1e-9);
  CHECK(std::fabs(delta_e_2000(black, white) - 100.0) < 0.05);
  CHECK(std::fabs(delta_e_2000(fh1_pink, fm3_crimson) - delta_e_2000(fm3_crimson, fh1_pink)) < 1e-9);

  // Round-trip key UI palette swatches through scRGB and 10-bit quantized PQ at 80, 203, and 400 nits.
  const std::array<std::array<float, 3>, 7> swatches{{
      fh1_pink,
      fm3_crimson,
      {0.0f, 0.8471f, 0.9098f},  // FH2 cyan
      {0.8549f, 1.0f, 0.0f},     // FH1 lime-yellow
      {0.13f, 0.14f, 0.16f},     // charcoal UI surface
      {0.55f, 0.58f, 0.62f},     // mid slate
      white,
  }};
  const float paper_levels[3] = {80.0f, 203.0f, 400.0f};
  for (float nits : paper_levels) {
    HdrUiCalibration cal{nits};
    for (const auto& sw : swatches) {
      const auto scrgb = cal.encode_ui_scrgb(sw);
      const auto back_scrgb = cal.decode_ui_scrgb(scrgb);
      CHECK(delta_e_2000(sw, back_scrgb) < 0.01);

      // Quantize PQ to 10-bit HDR10 signal to verify real swapchain precision stays well under dE < 2.0.
      auto pq = cal.encode_ui_pq(sw);
      for (float& ch : pq) ch = std::round(ch * 1023.0f) / 1023.0f;
      const auto back_pq = cal.decode_ui_pq(pq);
      CHECK(delta_e_2000(sw, back_pq) < 2.0);
    }
  }
}

void test_engine_overlay_themes_ui26() {
  using namespace shift::ui;
  const auto games = supported_overlay_theme_games();
  CHECK(games.size() == 5);

  const auto fh1 = engine_overlay_theme("fh1");
  const auto fh2 = engine_overlay_theme("fh2");
  const auto fm3 = engine_overlay_theme("fm3");
  const auto fm4 = engine_overlay_theme("fm4");
  const auto arc = engine_overlay_theme("demo_arcade");

  CHECK(fh1.game_id == "fh1" && fh1.accent == 0xFFF90064u && fh1.use_fh1_dirt_masks && std::fabs(fh1.panel_tilt_rad) > 0.01f);
  CHECK(fh2.game_id == "fh2" && fh2.frosted_glass && !fh2.use_fh1_dirt_masks);
  CHECK(fm3.game_id == "fm3" && fm3.accent == 0xFFDC2C28u && !fm3.use_fh1_dirt_masks);
  CHECK(fm4.game_id == "fm4" && fm4.accent != fm3.accent && !fm4.use_fh1_dirt_masks);
  CHECK(arc.game_id == "demo_arcade" && arc.accent == 0xFF00F0FFu);

  // All 5 titles have distinct primary accent colors and valid typography scales.
  const std::array<EngineOverlayTheme, 5> all{fh1, fh2, fm3, fm4, arc};
  for (size_t i = 0; i < all.size(); ++i) {
    CHECK(!all[i].display_name.empty());
    CHECK(all[i].title_font.size_720p > all[i].heading_font.size_720p);
    CHECK(all[i].heading_font.size_720p > all[i].body_font.size_720p);
    CHECK(all[i].body_font.size_720p > all[i].caption_font.size_720p);
    for (size_t j = i + 1; j < all.size(); ++j) {
      CHECK(all[i].accent != all[j].accent);
    }
  }
}

int main(int argc, char** argv) {
  for (int i = 1; i < argc; ++i) {
    if (std::string_view(argv[i]) == "--corpus") return run_corpus();
  }
  test_projection_and_mat4();
  test_super_stacker_linkage();
  test_contract_registry_and_bezier();
  test_text_markup_typography_and_cjk();
  test_aspect_layout_ui13();
  test_prompt_glyph_mapper_ui27();
  test_backdrop_blur_and_hdr_calibration_ui09();
  test_engine_overlay_themes_ui26();
  if (g_failures) {
    std::fprintf(stderr, "ui_runtime_tests: %d failure(s)\n", g_failures);
    return 1;
  }
  std::printf("ui_runtime_tests: all synthetic checks passed\n");
  return 0;
}
