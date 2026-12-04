#include "game_library.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>

#include "setup/title_fingerprint.h"

namespace launcher {
namespace {

namespace fs = std::filesystem;

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

std::string trim(std::string_view s) {
  size_t b = 0;
  while (b < s.size() && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
  size_t e = s.size();
  while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
  return std::string(s.substr(b, e - b));
}

std::string map_detected_title_to_game_id(setup::DetectedTitle t) {
  switch (t) {
    case setup::DetectedTitle::kFh1: return "fh1";
    case setup::DetectedTitle::kFh2: return "fh2";
    case setup::DetectedTitle::kFm3Disc1:
    case setup::DetectedTitle::kFm3Disc2: return "fm3";
    case setup::DetectedTitle::kFm4Disc1:
    case setup::DetectedTitle::kFm4Disc2: return "fm4";
    default: return {};
  }
}

}  // namespace

GameLibrary::GameLibrary() { init_defaults(LauncherPaths{}); }

void GameLibrary::init_defaults(const LauncherPaths& paths) {
  entries_.clear();
  active_id_ = "fh1";

  entries_.push_back(GameLibraryEntry{
      "fh1", "FH1", "Forza Horizon", 2012, "Open World", 0xE8195EFFu, true, false, "colorado",
      "NIS_SkylineGTRVSpecII_02", {}, {}, resolve_game_state_root(paths, "fh1"), {}, false});
  entries_.push_back(GameLibraryEntry{
      "fh2", "FH2", "Forza Horizon 2 (360)", 2014, "Open World", 0xF69818FFu, true, false, "Anthem", "FER_250GTO_64",
      {}, {}, resolve_game_state_root(paths, "fh2"), {}, false});
  entries_.push_back(GameLibraryEntry{
      "fm3", "FM3", "Forza Motorsport 3", 2009, "Circuit", 0xDC2C28FFu, true, true, "LagunaSeca", "PEU_206RC_04", {},
      {}, resolve_game_state_root(paths, "fm3"), {}, false});
  entries_.push_back(GameLibraryEntry{
      "fm4", "FM4", "Forza Motorsport 4", 2011, "Circuit", 0x3288F0FFu, true, true, "BerneseAlps", "", {}, {},
      resolve_game_state_root(paths, "fm4"), {}, false});
  entries_.push_back(GameLibraryEntry{
      "demo_arcade", "ARC", "Shift Arcade Demo", 2026, "Synthetic", 0x3FB96BFFu, false, false, "neon_oval",
      "apex_gt_turbo", {}, {}, resolve_game_state_root(paths, "demo_arcade"), "Built-in synthetic cartridge", true});
}

fs::path GameLibrary::resolve_game_state_root(const LauncherPaths& paths, std::string_view game_id) {
  const std::string id = lower_ascii(game_id);
  if (id.empty() || id == "fh1") {
    return paths.state_dir.empty() ? fs::path("state") : paths.state_dir;
  }
  const fs::path base = paths.data_root.empty() ? fs::path("data") : paths.data_root;
  return base / "games" / id;
}

const GameLibraryEntry* GameLibrary::find(std::string_view game_id) const {
  const std::string want = lower_ascii(game_id);
  for (const auto& e : entries_) {
    if (e.id == want) return &e;
  }
  return nullptr;
}

GameLibraryEntry* GameLibrary::find(std::string_view game_id) {
  const std::string want = lower_ascii(game_id);
  for (auto& e : entries_) {
    if (e.id == want) return &e;
  }
  return nullptr;
}

bool GameLibrary::select_game(std::string_view game_id) {
  if (auto* e = find(game_id)) {
    active_id_ = e->id;
    return true;
  }
  return false;
}

std::string GameLibrary::configure_source(std::string_view game_id, const fs::path& disc1_or_iso,
                                          const fs::path& disc2_optional, std::string* error) {
  std::error_code ec;
  if (disc1_or_iso.empty() || !fs::exists(disc1_or_iso, ec)) {
    if (error) *error = "selected path does not exist: " + disc1_or_iso.string();
    return {};
  }

  setup::TitleFingerprint fp{};
  if (is_iso_image_path(disc1_or_iso)) {
    fp = setup::fingerprint_iso_path(disc1_or_iso);
  } else {
    fp = setup::fingerprint_directory(disc1_or_iso);
  }

  std::string target_id = lower_ascii(game_id);
  if (target_id.empty()) {
    target_id = map_detected_title_to_game_id(fp.title);
  }
  if (target_id.empty()) {
    if (error) *error = "could not detect racing title from: " + disc1_or_iso.string();
    return {};
  }

  auto* entry = find(target_id);
  if (!entry) {
    if (error) *error = "unknown game_id: " + target_id;
    return {};
  }

  entry->disc1_path = disc1_or_iso;
  if (!disc2_optional.empty()) entry->disc2_path = disc2_optional;
  entry->detected_summary = fp.valid ? fp.summary : ("Configured: " + disc1_or_iso.filename().string());
  entry->installed = true;
  return entry->id;
}

bool GameLibrary::save(const fs::path& file_path, std::string* error) const {
  std::error_code ec;
  if (file_path.has_parent_path()) fs::create_directories(file_path.parent_path(), ec);
  std::ofstream f(file_path, std::ios::binary | std::ios::trunc);
  if (!f) {
    if (error) *error = "cannot write game library file: " + file_path.string();
    return false;
  }
  f << "active=" << active_id_ << "\n";
  for (const auto& e : entries_) {
    f << "[" << e.id << "]\n";
    f << "disc1=" << e.disc1_path.string() << "\n";
    f << "disc2=" << e.disc2_path.string() << "\n";
    f << "state=" << e.state_root.string() << "\n";
    f << "installed=" << (e.installed ? "1" : "0") << "\n";
    f << "summary=" << e.detected_summary << "\n";
  }
  return f.good();
}

bool GameLibrary::load(const fs::path& file_path) {
  std::ifstream f(file_path);
  if (!f) return false;
  std::string line;
  GameLibraryEntry* cur = nullptr;
  while (std::getline(f, line)) {
    const std::string t = trim(line);
    if (t.empty() || t[0] == '#') continue;
    if (t.front() == '[' && t.back() == ']') {
      cur = find(t.substr(1, t.size() - 2));
      continue;
    }
    const size_t eq = t.find('=');
    if (eq == std::string::npos) continue;
    const std::string k = lower_ascii(trim(t.substr(0, eq)));
    const std::string v = trim(t.substr(eq + 1));
    if (!cur) {
      if (k == "active") select_game(v);
      continue;
    }
    if (k == "disc1") cur->disc1_path = v;
    else if (k == "disc2") cur->disc2_path = v;
    else if (k == "state" && !v.empty()) cur->state_root = v;
    else if (k == "installed") cur->installed = (v == "1" || lower_ascii(v) == "true");
    else if (k == "summary") cur->detected_summary = v;
  }
  return true;
}

std::vector<std::string> GameLibrary::build_launch_args(const LauncherPaths& paths, const GameLibraryEntry& entry,
                                                        const MultiGameLaunchOptions& opts) {
  std::vector<std::string> args;
  args.push_back(paths.carview_bin.empty() ? "carview" : paths.carview_bin.string());
  args.push_back("--game");
  args.push_back(entry.id);
  if (!entry.disc1_path.empty()) {
    args.push_back("--game-dir");
    args.push_back(entry.disc1_path.string());
  }
  const std::string world = opts.world_override.empty() ? entry.default_world : opts.world_override;
  if (!world.empty() && entry.id != "fh1") {
    args.push_back("--world");
    args.push_back(world);
  }
  const std::string car = opts.car_override.empty() ? entry.default_car : opts.car_override;
  if (!car.empty()) {
    args.push_back("--car");
    args.push_back(car);
  }
  if (opts.ai_count > 0) {
    args.push_back("--ai-count");
    args.push_back(std::to_string(opts.ai_count));
  }
  if (!opts.preset.empty()) {
    args.push_back("--preset");
    args.push_back(opts.preset);
  }
  if (!opts.backend.empty() && opts.backend != "auto") {
    args.push_back("--backend");
    args.push_back(opts.backend);
  }
  if (opts.width > 0 && opts.height > 0) {
    args.push_back("--size");
    args.push_back(std::to_string(opts.width) + "x" + std::to_string(opts.height));
  }
  if (opts.fullscreen) args.push_back("--fullscreen");
  if (!opts.extra_args.empty()) {
    std::istringstream iss(opts.extra_args);
    std::string tok;
    while (iss >> tok) args.push_back(tok);
  }
  return args;
}

}  // namespace launcher
