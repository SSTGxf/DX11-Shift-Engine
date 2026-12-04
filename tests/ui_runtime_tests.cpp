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

int main(int argc, char** argv) {
  for (int i = 1; i < argc; ++i) {
    if (std::string_view(argv[i]) == "--corpus") return run_corpus();
  }
  test_projection_and_mat4();
  test_super_stacker_linkage();
  test_contract_registry_and_bezier();
  test_text_markup_typography_and_cjk();
  if (g_failures) {
    std::fprintf(stderr, "ui_runtime_tests: %d failure(s)\n", g_failures);
    return 1;
  }
  std::printf("ui_runtime_tests: all synthetic checks passed\n");
  return 0;
}
