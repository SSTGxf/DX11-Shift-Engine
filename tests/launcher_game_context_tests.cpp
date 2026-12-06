// Unit tests for per-game shift-launcher context, nested disc/update resolution,
// verification, isolated state root persistence, and active-game UI synchronization.
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include "launcher_game_context.h"
#include "launcher_state_sync.h"

namespace fs = std::filesystem;

namespace {

int g_failures = 0;

void expect(bool cond, const char* expr, int line) {
  if (!cond) {
    std::cerr << "FAIL line " << line << ": " << expr << "\n";
    ++g_failures;
  }
}

#define EXPECT(x) expect((x), #x, __LINE__)

struct TempDir {
  fs::path path;
  explicit TempDir(const char* name) {
    std::error_code ec;
    path = fs::temp_directory_path(ec) / ("shift_launcher_ctx_" + std::string(name));
    fs::remove_all(path, ec);
    fs::create_directories(path, ec);
  }
  ~TempDir() {
    std::error_code ec;
    fs::remove_all(path, ec);
  }
};

void touch_file(const fs::path& p, const std::string& data = "x") {
  std::error_code ec;
  fs::create_directories(p.parent_path(), ec);
  std::ofstream f(p, std::ios::binary | std::ios::trunc);
  f << data;
}

void make_fake_fh2_tree(const fs::path& root) {
  touch_file(root / "disc" / "media" / "tracks" / "Anthem" / "world.rmb", "anthem");
  touch_file(root / "disc" / "media" / "db" / "gamedb.slt", "SQLite format 3");
  touch_file(root / "disc" / "media" / "cars" / "LOT_2Eleven_09.zip", "PK");
  touch_file(root / "disc" / "media" / "cars" / "LAM_Huracan_14.zip", "PK");
  touch_file(root / "disc" / "media" / "audio" / "AMB_Default.fsb", "FSB4");
  touch_file(root / "disc" / "media" / "ui" / "UI4.zip", "PK");
  touch_file(root / "update" / "TU_54FD9324.bin", "CON ");
}

void make_fake_fh1_tree(const fs::path& root) {
  touch_file(root / "media" / "tracks" / "colorado" / "bin.zip", "PK");
  touch_file(root / "media" / "db" / "gamedb.slt", "SQLite format 3");
  touch_file(root / "media" / "cars" / "VIP_GTS_13.zip", "PK");
}

void make_fake_fm4_tree(const fs::path& root) {
  touch_file(root / "disc1" / "media" / "tracks" / "Bernese_Alps" / "track.bin", "alps");
  touch_file(root / "disc1" / "media" / "db" / "gamedb.slt", "SQLite format 3");
  touch_file(root / "disc1" / "media" / "cars" / "FER_458_09.zip", "PK");
  touch_file(root / "disc2" / "Content" / "0000000000000000" / "4D530910" / "pkg.bin", "LIVE");
}

void test_nested_resolution_and_fh2_verify() {
  TempDir tmp("fh2_nested");
  const fs::path game_dir = tmp.path / "lavender-mac" / "game";
  make_fake_fh2_tree(game_dir);

  const auto res = launcher::resolve_nested_game_source("fh2", game_dir);
  EXPECT(res.disc_root == game_dir / "disc");
  EXPECT(res.auto_companion == game_dir / "update");

  // Direct disc/ folder should also discover sibling ../update.
  const auto res_direct = launcher::resolve_nested_game_source("fh2", game_dir / "disc");
  EXPECT(res_direct.disc_root == game_dir / "disc");
  EXPECT(res_direct.auto_companion == game_dir / "update");

  const auto chk = launcher::verify_game_disc_source("fh2", game_dir, {});
  EXPECT(chk.valid);
  EXPECT(chk.resolved_root == game_dir / "disc");
  EXPECT(chk.car_archive_count == 2);
  EXPECT(chk.summary.find("Forza Horizon 2") != std::string::npos);
  EXPECT(chk.summary.find("TU2 detected") != std::string::npos);
  EXPECT(!chk.items.empty() && chk.items[0].label.find("Anthem") != std::string::npos);

  // Incomplete FH2 folder must report Anthem requirements, never FH1 Colorado.
  const fs::path empty_dir = tmp.path / "empty_fh2";
  fs::create_directories(empty_dir);
  const auto bad = launcher::verify_game_disc_source("fh2", empty_dir, {});
  EXPECT(!bad.valid);
  EXPECT(bad.summary.find("media/tracks/Anthem") != std::string::npos);
  EXPECT(bad.summary.find("colorado") == std::string::npos);
}

void test_wrong_title_guard_and_fm4() {
  TempDir tmp("wrong_title");
  const fs::path fh1_dir = tmp.path / "fh1";
  make_fake_fh1_tree(fh1_dir);
  const auto wrong = launcher::verify_game_disc_source("fh2", fh1_dir, {});
  EXPECT(!wrong.valid);

  const fs::path fm4_root = tmp.path / "fm4";
  make_fake_fm4_tree(fm4_root);
  const auto res_fm4 = launcher::resolve_nested_game_source("fm4", fm4_root);
  EXPECT(res_fm4.disc_root == fm4_root / "disc1");
  EXPECT(res_fm4.auto_companion == fm4_root / "disc2");

  const auto chk_fm4 = launcher::verify_game_disc_source("fm4", fm4_root, {});
  EXPECT(chk_fm4.valid);
  EXPECT(chk_fm4.summary.find("Forza Motorsport 4") != std::string::npos);
  EXPECT(chk_fm4.summary.find("Disc 2 detected") != std::string::npos);
}

void test_fh2_setup_persistence_and_ui_sync() {
  TempDir tmp("sync_persist");
  const fs::path fh2_dir = tmp.path / "game";
  make_fake_fh2_tree(fh2_dir);

  launcher::LauncherUiState st;
  st.paths.data_root = tmp.path / "appdata";
  st.paths.state_dir = st.paths.data_root / "state";
  st.paths.play_dir = st.paths.data_root / "play";
  st.paths.mods_dir = st.paths.data_root / "mods";
  st.paths.settings_file = st.paths.data_root / "settings.txt";
  st.game_library.init_defaults(st.paths);

  st.game_library.select_game("fh2");
  launcher::sync_ui_state_for_active_game(st);
  EXPECT(st.state_path_input == (st.paths.data_root / "games" / "fh2").string());
  EXPECT(launcher::active_mods_dir(st) == (st.paths.data_root / "games" / "fh2" / "mods"));

  bool before_ready = false;
  std::string before_title;
  std::string before_sub;
  launcher::summarize_active_game_sidebar_status(st.game_library, st.play_cfg, before_ready, before_title, before_sub);
  EXPECT(!before_ready);
  EXPECT(before_title.find("FH2") != std::string::npos);

  st.disc_path_input = fh2_dir.string();
  launcher::handle_setup_verify(st);
  EXPECT(st.disc_check.valid);
  EXPECT(st.companion_path_input == (fh2_dir / "update").string());

  launcher::SetupRunner runner;
  const bool started_async = launcher::handle_setup_run(st, runner);
  EXPECT(!started_async);
  EXPECT(st.setup_progress.finished && st.setup_progress.success);
  EXPECT(st.disc_path_input == (fh2_dir / "disc").string());

  const auto* fh2 = st.game_library.find("fh2");
  EXPECT(fh2 != nullptr && fh2->installed);
  EXPECT(fh2->disc1_path == fh2_dir / "disc");
  EXPECT(fh2->tu_path == fh2_dir / "update");
  EXPECT(fh2->state_root == st.paths.data_root / "games" / "fh2");
  EXPECT(fs::is_directory(fh2->state_root));

  bool after_ready = false;
  std::string after_title;
  std::string after_sub;
  launcher::summarize_active_game_sidebar_status(st.game_library, st.play_cfg, after_ready, after_title, after_sub);
  EXPECT(after_ready);
  EXPECT(after_title.find("FH2") != std::string::npos && after_title.find("Ready") != std::string::npos);

  // Reload games_library.ini into a clean library to confirm full persistence.
  launcher::GameLibrary reloaded;
  reloaded.init_defaults(st.paths);
  EXPECT(reloaded.load(st.paths.data_root / "games_library.ini"));
  const auto* fh2_r = reloaded.find("fh2");
  EXPECT(fh2_r != nullptr && fh2_r->installed);
  EXPECT(fh2_r->disc1_path == fh2_dir / "disc");
  EXPECT(fh2_r->tu_path == fh2_dir / "update");
  EXPECT(fh2_r->state_root == st.paths.data_root / "games" / "fh2");

  // Switching back to FH1 restores FH1 state_dir and clears companion field.
  st.game_library.select_game("fh1");
  launcher::sync_ui_state_for_active_game(st);
  EXPECT(st.state_path_input == st.paths.state_dir.string());
  EXPECT(st.companion_path_input.empty());
  EXPECT(launcher::active_mods_dir(st) == st.paths.mods_dir);

  // Selecting an FH2 folder while on FH1 auto-switches to FH2 and configures it.
  launcher::handle_disc_source_selected(st, fh2_dir, false);
  EXPECT(st.game_library.active_game_id() == "fh2");
  EXPECT(st.disc_check.valid);
  EXPECT(st.companion_path_input == (fh2_dir / "update").string());
  EXPECT(!st.content_status.packages.empty());
  EXPECT(st.content_status.packages[0].id == "fh2_tu2" && st.content_status.packages[0].installed);
}

void test_per_game_labels() {
  launcher::GameLibrary lib;
  lib.select_game("fh2");
  EXPECT(launcher::game_page_header(lib, "Setup").find("Forza Horizon 2") != std::string::npos);
  EXPECT(launcher::game_companion_label("fh1").empty());
  EXPECT(launcher::game_companion_label("fh2") == "Title Update");
  EXPECT(launcher::game_companion_label("fm3") == "Install Disc 2");
  EXPECT(launcher::game_companion_label("fm4") == "Install Disc 2");
  EXPECT(launcher::game_saves_import_heading("fh2").find("Xbox 360") != std::string::npos);
  launcher::DiscVerification dummy;
  EXPECT(launcher::game_setup_mode_summary("fh2", dummy).find("Direct-from-disc") != std::string::npos);
}

void test_shared_roms_folder_tu_filtering() {
  TempDir td("shared_roms_tu");
  const fs::path& tmp = td.path;
  touch_file(tmp / "FH1 title update 12.0.4.7z", "7z-archive");
  touch_file(tmp / "Forza Horizon (World) (v4) (4000D145) (Title Update).zip", "PK\x03\x04");
  touch_file(tmp / "Forza Horizon 2 (World) (v2) (54FD9324) (Title Update).zip", "PK\x03\x04");
  touch_file(tmp / "Forza Horizon 2 (USA).iso", "iso");

  EXPECT(!launcher::is_supported_title_update_path(tmp / "FH1 title update 12.0.4.7z"));
  EXPECT(launcher::is_supported_title_update_path(tmp / "Forza Horizon 2 (World) (v2) (54FD9324) (Title Update).zip"));

  const auto res = launcher::resolve_nested_game_source("fh2", tmp / "Forza Horizon 2 (USA).iso");
  EXPECT(res.auto_companion == tmp / "Forza Horizon 2 (World) (v2) (54FD9324) (Title Update).zip");
}

}  // namespace

int main() {
  test_nested_resolution_and_fh2_verify();
  test_wrong_title_guard_and_fm4();
  test_fh2_setup_persistence_and_ui_sync();
  test_per_game_labels();
  test_shared_roms_folder_tu_filtering();
  if (g_failures > 0) {
    std::cerr << g_failures << " test assertion(s) failed.\n";
    return 1;
  }
  std::cout << "launcher_game_context_tests: all assertions passed.\n";
  return 0;
}
