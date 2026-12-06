// Unit tests for Parity Tooling v2 C++ primitives: shared presets, asset
// overlap/integrity auditor, and real UI4 runtime tree exporter.
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "drive_cli.h"
#include "multi_game_asset_audit.h"
#include "multi_game_preset_config.h"
#include "ui4_tree_export.h"

namespace {

int g_failures = 0;

void expect(bool cond, const char* expr, int line) {
  if (!cond) {
    std::cerr << "FAIL line " << line << ": " << expr << "\n";
    ++g_failures;
  }
}

#define EXPECT(x) expect((x), #x, __LINE__)

void test_preset_config() {
  EXPECT(carview::parse_multi_game_graphics_preset("retail_360") == carview::MultiGameGraphicsPreset::kRetail360);
  EXPECT(carview::parse_multi_game_graphics_preset("default") == carview::MultiGameGraphicsPreset::kDefault);

  carview::DriveConfig cfg;
  cfg.game_id = "fh2";
  carview::apply_deterministic_runtime_defaults(cfg, false, false);
  EXPECT(cfg.deterministic);
  EXPECT(cfg.mods_off);
  EXPECT(cfg.traffic_seed == 1);
  EXPECT(cfg.race_options.seed == 1);

  carview::apply_multi_game_graphics_preset(cfg, carview::MultiGameGraphicsPreset::kRetail360, false, false);
  EXPECT(cfg.graphics_preset == "retail_360");
  EXPECT(cfg.width == 1280u && cfg.height == 720u);
  EXPECT(cfg.cli_graphics.ssao == carview::modern::SsaoQuality::kOff);
  EXPECT(cfg.cli_graphics.fps_cap == 30);
}

void test_asset_overlap_and_audit_json() {
  // Identical bounding boxes for stock + aftermarket bumper variant -> must flag overlap!
  std::vector<carview::PartBoundsRecord> bad_parts = {
      {"bumperF", {-0.95f, 0.15f, 1.80f}, {0.95f, 0.72f, 2.35f}, false},
      {"bumperFa", {-0.95f, 0.15f, 1.80f}, {0.95f, 0.72f, 2.35f}, false},
      {"interior", {-0.75f, 0.40f, -0.80f}, {0.75f, 1.15f, 0.70f}, false},
      {"interior_tub", {-0.74f, 0.40f, -0.80f}, {0.74f, 1.15f, 0.70f}, true},
  };
  std::vector<std::string> pairs;
  uint32_t cockpit_dups = 0;
  const uint32_t overlaps = carview::audit_car_part_overlaps(bad_parts, 0.60f, &pairs, &cockpit_dups);
  EXPECT(overlaps == 1u);
  EXPECT(cockpit_dups == 1u);
  EXPECT(pairs.size() == 2u);

  // Disjoint stock parts -> zero overlaps!
  std::vector<carview::PartBoundsRecord> clean_parts = {
      {"bumperF", {-0.95f, 0.15f, 1.80f}, {0.95f, 0.72f, 2.35f}, false},
      {"bumperR", {-0.95f, 0.15f, -2.35f}, {0.95f, 0.72f, -1.80f}, false},
      {"hood", {-0.80f, 0.75f, 0.70f}, {0.80f, 0.98f, 1.95f}, false},
  };
  uint32_t clean_cockpit = 0;
  EXPECT(carview::audit_car_part_overlaps(clean_parts, 0.60f, nullptr, &clean_cockpit) == 0u);
  EXPECT(clean_cockpit == 0u);

  carview::reset_multi_game_asset_audit("fh2");
  auto& aud = carview::active_multi_game_asset_audit();
  aud.reverse_z_enabled = true;
  aud.backface_cull_enabled = true;
  carview::CarAssetAuditEntry entry{};
  entry.media_name = "LAM_Huracan_14";
  entry.carbin_member = "lam_huracan_14_lod0.carbin";
  entry.body_atlas_member = "nodamage_lod0.xds";
  aud.record_car(entry);
  EXPECT(aud.tier1_passed());

  const auto tmp_json = std::filesystem::temp_directory_path() / "shift_parity_v2_audit_test.json";
  std::string err;
  EXPECT(carview::write_asset_audit_json(tmp_json, aud, err));
  std::ifstream ifs(tmp_json);
  std::string txt((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
  EXPECT(txt.find("\"passed\": true") != std::string::npos);
  EXPECT(txt.find("\"LAM_Huracan_14\"") != std::string::npos);
  std::error_code ec;
  std::filesystem::remove(tmp_json, ec);
}

void test_real_ui4_tree_export() {
  carview::ui::List lst;
  // Fullscreen scrim should be ignored; real widgets in top_bar & bottom_right should be measured.
  lst.rect(0.0f, 0.0f, 1280.0f, 720.0f, carview::ui::rgba(0, 0, 0, 120), 0.0f);
  lst.rect(80.0f, 24.0f, 420.0f, 56.0f, carview::ui::rgba(255, 255, 255, 255), 4.0f);
  lst.rect(1040.0f, 540.0f, 1210.0f, 690.0f, carview::ui::rgba(240, 140, 20, 255), 8.0f);

  std::vector<carview::Fh1UiTextNode> nodes;
  carview::export_real_ui4_nodes(lst.items(), "947_hud", 1280u, 720u, nodes);
  EXPECT(nodes.size() == 2u);
  bool saw_top = false, saw_br = false;
  for (const auto& n : nodes) {
    if (n.path == "947_hud/top_bar") {
      saw_top = true;
      EXPECT(n.screen_bbox[0] == 80.0f && n.screen_bbox[2] == 420.0f);
    }
    if (n.path == "947_hud/bottom_right") {
      saw_br = true;
      EXPECT(n.screen_bbox[0] == 1040.0f && n.screen_bbox[3] == 690.0f);
    }
  }
  EXPECT(saw_top && saw_br);
}

}  // namespace

int main() {
  test_preset_config();
  test_asset_overlap_and_audit_json();
  test_real_ui4_tree_export();
  if (g_failures > 0) {
    std::cerr << g_failures << " test assertion(s) failed.\n";
    return 1;
  }
  std::cout << "parity_v2_tooling_tests: all assertions passed.\n";
  return 0;
}
