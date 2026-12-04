#include "games/fm3/fm3_save.h"

#include <sqlite3.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <locale>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

#include "cars/physics.h"
#include "drive/save.h"
#include "garage/tuning.h"

namespace shift::games::fm3 {
namespace fs = std::filesystem;

namespace {

std::string to_lower_ascii(std::string_view s) {
  std::string out;
  out.reserve(s.size());
  for (unsigned char c : s) out.push_back(static_cast<char>(std::tolower(c)));
  return out;
}

std::string sanitize_filename(std::string_view s) {
  std::string out;
  out.reserve(s.size());
  for (unsigned char c : s) {
    if (std::isalnum(c) || c == '-' || c == '_') {
      out.push_back(static_cast<char>(std::tolower(c)));
    } else {
      out.push_back('_');
    }
  }
  if (out.empty()) out = "lap";
  return out;
}

std::string path_to_utf8(const fs::path& p) {
  const auto u8 = p.u8string();
  return std::string(reinterpret_cast<const char*>(u8.data()), u8.size());
}

bool read_all_bytes(const fs::path& p, std::vector<uint8_t>& out) {
  std::ifstream f(p, std::ios::binary | std::ios::ate);
  if (!f) return false;
  const std::streamoff sz = f.tellg();
  if (sz < 0) return false;
  out.resize(static_cast<size_t>(sz));
  f.seekg(0, std::ios::beg);
  if (sz > 0 && !f.read(reinterpret_cast<char*>(out.data()), sz)) return false;
  return true;
}

bool read_all_text(const fs::path& p, std::string& out) {
  std::ifstream f(p, std::ios::binary);
  if (!f) return false;
  std::ostringstream ss;
  ss << f.rdbuf();
  out = ss.str();
  return true;
}

std::string quote_id(std::string_view id) {
  std::string out = "\"";
  for (char c : id) {
    if (c == '"') {
      out += "\"\"";
    } else {
      out.push_back(c);
    }
  }
  out.push_back('"');
  return out;
}

std::unordered_map<std::string, std::string> index_sqlite_tables(sqlite3* db) {
  std::unordered_map<std::string, std::string> out;
  sqlite3_stmt* st = nullptr;
  if (sqlite3_prepare_v2(db, "SELECT name FROM sqlite_master WHERE type='table'", -1, &st, nullptr) != SQLITE_OK) {
    return out;
  }
  while (sqlite3_step(st) == SQLITE_ROW) {
    const unsigned char* t = sqlite3_column_text(st, 0);
    if (t) {
      std::string name(reinterpret_cast<const char*>(t));
      out[to_lower_ascii(name)] = name;
    }
  }
  sqlite3_finalize(st);
  return out;
}

int find_col_ci(sqlite3_stmt* st, std::initializer_list<std::string_view> names) {
  const int n = sqlite3_column_count(st);
  for (std::string_view want : names) {
    const std::string want_low = to_lower_ascii(want);
    for (int i = 0; i < n; ++i) {
      const char* cn = sqlite3_column_name(st, i);
      if (cn && to_lower_ascii(cn) == want_low) return i;
    }
  }
  return -1;
}

int64_t stmt_i64(sqlite3_stmt* st, int col, int64_t fallback = 0) {
  if (col < 0 || sqlite3_column_type(st, col) == SQLITE_NULL) return fallback;
  return sqlite3_column_int64(st, col);
}

double stmt_f64(sqlite3_stmt* st, int col, double fallback = 0.0) {
  if (col < 0 || sqlite3_column_type(st, col) == SQLITE_NULL) return fallback;
  return sqlite3_column_double(st, col);
}

}  // namespace

void Fm3CareerSave::capture_from(const Fm3SeasonPlayDirector& season_dir, const Fm3EventList& event_list,
                                 const Fm3ProgressionSystem& prog) {
  season = season_dir.state();
  credits = prog.credits();
  total_winnings = prog.total_winnings();
  driver_xp = prog.driver_xp();
  driver_level = prog.driver_level();
  last_rewarded_level = prog.last_rewarded_level();
  initial_car_id = prog.initial_car_id();
  awarded_prize_cars = prog.awarded_prize_cars();
  difficulty = prog.difficulty();

  car_progress.clear();
  for (const auto& [_, cp] : prog.all_car_progress()) car_progress.push_back(cp);
  std::sort(car_progress.begin(), car_progress.end(),
            [](const Fm3CarProgress& a, const Fm3CarProgress& b) { return a.car_id < b.car_id; });

  manufacturer_affinity.clear();
  for (const auto& [_, aff] : prog.all_affinities()) manufacturer_affinity.push_back(aff);
  std::sort(manufacturer_affinity.begin(), manufacturer_affinity.end(),
            [](const Fm3ManufacturerAffinity& a, const Fm3ManufacturerAffinity& b) { return a.make_id < b.make_id; });

  event_results.clear();
  for (const auto& [_, ep] : event_list.all_progress()) event_results.push_back(ep);
  std::sort(event_results.begin(), event_results.end(),
            [](const Fm3EventProgress& a, const Fm3EventProgress& b) { return a.event_id < b.event_id; });
}

void Fm3CareerSave::apply_to(Fm3SeasonPlayDirector& season_dir, Fm3EventList& event_list,
                             Fm3ProgressionSystem& prog) const {
  season_dir.mutable_state() = season;
  prog.set_credits(credits);
  prog.set_total_winnings(total_winnings);
  prog.set_driver_xp(driver_xp);
  prog.set_driver_level(driver_level);
  prog.set_last_rewarded_level(last_rewarded_level);
  prog.set_initial_car_id(initial_car_id);
  prog.set_awarded_prize_cars(awarded_prize_cars);
  prog.mutable_difficulty() = difficulty;
  for (const auto& cp : car_progress) prog.set_car_progress(cp);
  for (const auto& aff : manufacturer_affinity) prog.set_manufacturer_affinity(aff);

  event_list.clear();
  for (const auto& ep : event_results) event_list.set_progress(ep);
}

std::string fm3_career_to_text(const Fm3CareerSave& save) {
  std::ostringstream os;
  os.imbue(std::locale::classic());
  os << std::fixed << std::setprecision(6);
  os << "shift-fm3-career " << Fm3CareerSave::kVersion << "\n";

  // Season Play state
  os << "season " << save.season.year << " " << save.season.week << " " << save.season.day_of_week << " "
     << save.season.current_target_class << " " << save.season.championships_won << " "
     << (save.season.season_play_complete ? 1 : 0) << "\n";
  os << "championship " << (save.season.active_championship ? 1 : 0) << " " << save.season.active_championship_event_id
     << " " << save.season.active_championship_race_index << " " << save.season.active_championship_total_races << "\n";
  for (const auto& st : save.season.standings) {
    os << "champ_standing " << st.driver_index << " " << (st.is_player ? 1 : 0) << " " << st.points << " " << st.wins
       << " " << (st.label.empty() ? "DRIVER" : st.label) << "\n";
  }
  if (!save.season.completed_season_events.empty()) {
    os << "season_done";
    for (int64_t id : save.season.completed_season_events) os << " " << id;
    os << "\n";
  }

  // Progression & Credits
  os << "credits " << save.credits << " " << save.total_winnings << "\n";
  os << "driver " << save.driver_level << " " << save.driver_xp << " " << save.last_rewarded_level << " "
     << save.initial_car_id << "\n";
  if (!save.awarded_prize_cars.empty()) {
    os << "prize_cars";
    for (int64_t id : save.awarded_prize_cars) os << " " << id;
    os << "\n";
  }
  for (const auto& cp : save.car_progress) {
    os << "car_progress " << cp.car_id << " " << cp.make_id << " " << cp.level << " " << cp.xp << "\n";
  }
  for (const auto& aff : save.manufacturer_affinity) {
    os << "affinity " << aff.make_id << " " << aff.level << " " << aff.xp << "\n";
  }

  // Career Stats & Difficulty/Assists
  os << "stats " << save.stats.num_races << " " << save.stats.num_victories << " " << save.stats.num_podiums << " "
     << save.stats.total_distance_m << " " << save.stats.top_speed_ms << "\n";
  os << "difficulty " << (save.difficulty.autobrake ? 1 : 0) << " " << (save.difficulty.abs ? 1 : 0) << " "
     << (save.difficulty.stm ? 1 : 0) << " " << (save.difficulty.tcs ? 1 : 0) << " "
     << static_cast<int>(save.difficulty.steering) << " " << static_cast<int>(save.difficulty.shifting) << " "
     << static_cast<int>(save.difficulty.suggested_line) << " " << static_cast<int>(save.difficulty.damage) << " "
     << static_cast<int>(save.difficulty.ai_difficulty) << "\n";

  // Event List medals & Race results
  for (const auto& ev : save.event_results) {
    os << "event_result " << ev.event_id << " " << ev.best_place << " " << static_cast<int>(ev.trophy) << " "
       << ev.races_completed << " " << ev.total_races << "\n";
  }
  for (const auto& [rid, place] : save.race_results) {
    os << "race_result " << rid << " " << place << "\n";
  }

  // Best laps / ghosts
  for (const auto& bl : save.best_laps) {
    os << "best_lap " << (bl.track_id.empty() ? "unknown" : bl.track_id) << " " << bl.car_id << " " << bl.lap_time_s
       << " " << (bl.clean ? 1 : 0) << " " << (bl.ghost_file.empty() ? "-" : bl.ghost_file) << "\n";
  }
  return os.str();
}

bool fm3_career_from_text(std::string_view text, Fm3CareerSave& out, std::string* err) {
  out = Fm3CareerSave{};
  std::istringstream is{std::string(text)};
  is.imbue(std::locale::classic());
  std::string line;
  if (!std::getline(is, line)) {
    if (err) *err = "empty fm3_career.txt";
    return false;
  }
  if (!line.empty() && line.back() == '\r') line.pop_back();
  {
    std::istringstream hdr(line);
    std::string magic;
    int ver = 0;
    if (!(hdr >> magic >> ver) || magic != "shift-fm3-career") {
      if (err) *err = "invalid fm3_career.txt header";
      return false;
    }
    if (ver > Fm3CareerSave::kVersion || ver < 1) {
      if (err) *err = "unsupported fm3_career.txt version " + std::to_string(ver);
      return false;
    }
  }

  while (std::getline(is, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.empty()) continue;
    std::istringstream ls(line);
    ls.imbue(std::locale::classic());
    std::string key;
    if (!(ls >> key)) continue;

    if (key == "season") {
      int done = 0;
      if (ls >> out.season.year >> out.season.week >> out.season.day_of_week >> out.season.current_target_class >>
          out.season.championships_won >> done) {
        out.season.season_play_complete = (done != 0);
      }
    } else if (key == "championship") {
      int act = 0;
      if (ls >> act >> out.season.active_championship_event_id >> out.season.active_championship_race_index >>
          out.season.active_championship_total_races) {
        out.season.active_championship = (act != 0);
      }
    } else if (key == "champ_standing") {
      Fm3ChampionshipStanding st;
      int is_p = 0;
      if (ls >> st.driver_index >> is_p >> st.points >> st.wins >> st.label) {
        st.is_player = (is_p != 0);
        out.season.standings.push_back(std::move(st));
      }
    } else if (key == "season_done") {
      int64_t id = 0;
      while (ls >> id) out.season.completed_season_events.push_back(id);
    } else if (key == "credits") {
      ls >> out.credits >> out.total_winnings;
    } else if (key == "driver") {
      ls >> out.driver_level >> out.driver_xp >> out.last_rewarded_level >> out.initial_car_id;
    } else if (key == "prize_cars") {
      int64_t id = 0;
      while (ls >> id) out.awarded_prize_cars.push_back(id);
    } else if (key == "car_progress") {
      Fm3CarProgress cp;
      if (ls >> cp.car_id >> cp.make_id >> cp.level >> cp.xp) {
        out.car_progress.push_back(cp);
      }
    } else if (key == "affinity") {
      Fm3ManufacturerAffinity aff;
      if (ls >> aff.make_id >> aff.level >> aff.xp) {
        out.manufacturer_affinity.push_back(aff);
      }
    } else if (key == "stats") {
      ls >> out.stats.num_races >> out.stats.num_victories >> out.stats.num_podiums >> out.stats.total_distance_m >>
          out.stats.top_speed_ms;
    } else if (key == "difficulty") {
      int ab = 0, abs = 1, stm = 1, tcs = 1, steer = 1, shift = 0, line_m = 1, dmg = 0, ai = 1;
      if (ls >> ab >> abs >> stm >> tcs >> steer >> shift >> line_m >> dmg >> ai) {
        out.difficulty.autobrake = (ab != 0);
        out.difficulty.abs = (abs != 0);
        out.difficulty.stm = (stm != 0);
        out.difficulty.tcs = (tcs != 0);
        out.difficulty.steering = static_cast<Fm3SteeringAssist>(std::clamp(steer, 0, 1));
        out.difficulty.shifting = static_cast<Fm3ShiftingMode>(std::clamp(shift, 0, 2));
        out.difficulty.suggested_line = static_cast<Fm3SuggestedLine>(std::clamp(line_m, 0, 2));
        out.difficulty.damage = static_cast<Fm3DamageMode>(std::clamp(dmg, 0, 2));
        out.difficulty.ai_difficulty = static_cast<Fm3AiDifficulty>(std::clamp(ai, 0, 2));
      }
    } else if (key == "event_result") {
      Fm3EventProgress ep;
      int tr = 0;
      if (ls >> ep.event_id >> ep.best_place >> tr >> ep.races_completed >> ep.total_races) {
        ep.trophy = static_cast<Fm3Trophy>(std::clamp(tr, 0, 3));
        out.event_results.push_back(ep);
      }
    } else if (key == "race_result") {
      int64_t rid = 0;
      int place = 0;
      if (ls >> rid >> place) out.race_results.emplace_back(rid, place);
    } else if (key == "best_lap") {
      Fm3BestLapRecord bl;
      int clean = 1;
      if (ls >> bl.track_id >> bl.car_id >> bl.lap_time_s >> clean >> bl.ghost_file) {
        bl.clean = (clean != 0);
        if (bl.ghost_file == "-") bl.ghost_file.clear();
        out.best_laps.push_back(std::move(bl));
      }
    }
  }
  return true;
}

fs::path fm3_save_directory(const fs::path& state_root) {
  return profile::profiles::resolve_title_save_paths(state_root, "fm3", false).default_save_dir;
}

bool save_fm3_career(const fs::path& state_root, const Fm3CareerSave& save, std::string* err) {
  const fs::path dir = fm3_save_directory(state_root);
  std::error_code ec;
  fs::create_directories(dir, ec);

  Fm3CareerSave copy = save;

  // 1. Persist ghosts under <save_dir>/ghosts/*.ghost and ensure best_laps reference them.
  const fs::path ghosts_dir = dir / "ghosts";
  for (const auto& g : copy.ghosts) {
    if (!g.valid()) continue;
    const std::string fname = sanitize_filename(g.track_id) + ".ghost";
    if (!drive::atomic_write_file(ghosts_dir / fname, serialize_ghost_lap(g), err)) return false;
    bool updated = false;
    for (auto& bl : copy.best_laps) {
      if (bl.track_id == g.track_id) {
        bl.car_id = g.car_id;
        bl.lap_time_s = g.lap_time_s;
        bl.clean = g.clean;
        bl.ghost_file = fname;
        updated = true;
        break;
      }
    }
    if (!updated) {
      copy.best_laps.push_back(Fm3BestLapRecord{g.track_id, g.car_id, g.lap_time_s, g.clean, fname});
    }
  }

  // 2. Persist named tunes under <state_root>/games/fm3/tunes/*.tune.
  Fm3TuningStore tune_store;
  for (const auto& t : copy.saved_tunes) {
    if (!tune_store.save_setup(state_root, t, err)) return false;
  }

  // 3. Persist garage.txt atomically.
  if (!garage::write_garage(dir / "garage.txt", copy.garage, err)) return false;

  // 4. Persist fm3_career.txt atomically.
  return drive::atomic_write_file(dir / "fm3_career.txt", fm3_career_to_text(copy), err);
}

bool load_fm3_career(const fs::path& state_root, Fm3CareerSave& out, std::string* err) {
  out = Fm3CareerSave{};
  const fs::path dir = fm3_save_directory(state_root);
  const fs::path career_file = dir / "fm3_career.txt";
  std::error_code ec;
  if (!fs::exists(career_file, ec)) {
    if (err) err->clear();
    return false;
  }

  std::string text;
  if (!read_all_text(career_file, text)) {
    if (err) *err = "failed reading " + career_file.string();
    return false;
  }
  if (!fm3_career_from_text(text, out, err)) return false;

  // Load garage.txt if present.
  const fs::path garage_file = dir / "garage.txt";
  if (fs::exists(garage_file, ec)) {
    std::string gerr;
    if (!garage::read_garage(garage_file, out.garage, &gerr) && !gerr.empty()) {
      if (err) *err = gerr;
      return false;
    }
  }

  // Load saved tunes from <state_root>/games/fm3/tunes/*.tune.
  Fm3TuningStore tune_store;
  for (const auto& stem : tune_store.list_setups(state_root)) {
    Fm3NamedTune t;
    if (tune_store.load_setup(state_root, stem, t, nullptr)) {
      out.saved_tunes.push_back(std::move(t));
    }
  }

  // Load ghosts from <save_dir>/ghosts/*.ghost.
  const fs::path ghosts_dir = dir / "ghosts";
  if (fs::is_directory(ghosts_dir, ec)) {
    std::vector<fs::path> ghost_files;
    for (const auto& entry : fs::directory_iterator(ghosts_dir, ec)) {
      if (entry.is_regular_file(ec) && entry.path().extension() == ".ghost") {
        ghost_files.push_back(entry.path());
      }
    }
    std::sort(ghost_files.begin(), ghost_files.end());
    for (const auto& gp : ghost_files) {
      std::string gtext;
      Fm3GhostLap gl;
      if (read_all_text(gp, gtext) && parse_ghost_lap(gtext, gl, nullptr)) {
        out.ghosts.push_back(std::move(gl));
      }
    }
  }
  return true;
}

// -----------------------------------------------------------------------------
// Fm3ProfileImporter (Read-Only Cobalt Shift / FM3-ReGPU / Xenia Importer)
// -----------------------------------------------------------------------------

bool Fm3ProfileImporter::can_import(const fs::path& export_dir) const {
  std::error_code ec;
  return fs::is_regular_file(export_dir / "ForzaProfile.body", ec) &&
         fs::is_regular_file(export_dir / "PlayerDatabase.sqlite", ec);
}

bool Fm3ProfileImporter::import_fm3_career(const fs::path& export_dir, Fm3CareerSave& out_career,
                                           profile::ProfileImportResult* out_generic, std::string* err) const {
  out_career = Fm3CareerSave{};
  profile::ProfileImportResult gen;
  gen.source_game_id = "fm3";
  gen.target_game_id = "fm3";

  // 1. Parse ForzaProfile.body (read-only).
  std::vector<uint8_t> body_bytes;
  if (!read_all_bytes(export_dir / "ForzaProfile.body", body_bytes)) {
    const std::string msg = "missing ForzaProfile.body in " + export_dir.string();
    if (err) *err = msg;
    if (out_generic) {
      gen.error = msg;
      *out_generic = std::move(gen);
    }
    return false;
  }

  profile::Body body;
  std::string perr;
  if (!profile::parse_body(body_bytes, body, &perr)) {
    const std::string msg = "failed to parse ForzaProfile.body: " + perr;
    if (err) *err = msg;
    if (out_generic) {
      gen.error = msg;
      *out_generic = std::move(gen);
    }
    return false;
  }

  auto find_num = [&](std::initializer_list<std::string_view> paths, int64_t fallback = 0) -> int64_t {
    for (std::string_view p : paths) {
      if (const profile::Field* f = profile::find(body.fields, p)) return f->value.as_int();
    }
    return fallback;
  };
  auto find_real = [&](std::initializer_list<std::string_view> paths, double fallback = 0.0) -> double {
    for (std::string_view p : paths) {
      if (const profile::Field* f = profile::find(body.fields, p)) return f->value.as_double();
    }
    return fallback;
  };

  out_career.credits = find_num({"Main/Credits", "Credits"}, 0);
  out_career.total_winnings = find_num({"Main/TotalWinnings", "TotalWinnings"}, out_career.credits);
  out_career.driver_xp = find_num({"Main/DriverXP", "Main/XP", "XP"}, 0);
  out_career.driver_level = std::clamp<int>(static_cast<int>(find_num({"Main/Level", "Main/DriverLevel", "Level"}, 1)),
                                            1, Fm3ProgressionSystem::kMaxDriverLevel);
  out_career.last_rewarded_level =
      std::max(1, static_cast<int>(find_num({"Main/LastRewardedLevel", "LastRewardedLevel"}, out_career.driver_level)));
  out_career.initial_car_id = find_num({"Main/InitialCarId", "Main/InitialCar", "InitialCarId"}, 0);
  const int64_t career_car = find_num({"Main/CareerCar", "CareerCar"}, 0);
  out_career.stats.num_races = find_num({"Main/NumRaces", "NumRaces"}, 0);
  out_career.stats.num_victories = find_num({"Main/NumVictories", "NumVictories"}, 0);
  out_career.stats.num_podiums = find_num({"Main/NumPodiums", "NumPodiums"}, 0);
  out_career.stats.total_distance_m = find_real({"Main/TotalDistanceDriven", "TotalDistanceDriven"}, 0.0);
  out_career.stats.top_speed_ms = find_real({"Main/TopSpeed", "TopSpeed"}, 0.0);

  out_career.season.year =
      std::clamp<int>(static_cast<int>(find_num({"Main/SeasonYear", "Season/Year"}, 1)), 1, 6);
  out_career.season.week =
      std::max(0, static_cast<int>(find_num({"Main/SeasonWeek", "Season/Week"}, 0)));
  out_career.season.current_target_class = Fm3SeasonPlayDirector::season_target_class(out_career.season.year);

  // 2. Open PlayerDatabase.sqlite strictly READONLY.
  const fs::path db_path = export_dir / "PlayerDatabase.sqlite";
  sqlite3* db = nullptr;
  if (sqlite3_open_v2(path_to_utf8(db_path).c_str(), &db, SQLITE_OPEN_READONLY, nullptr) != SQLITE_OK) {
    const std::string msg = "failed to open PlayerDatabase.sqlite read-only: " +
                            std::string(db ? sqlite3_errmsg(db) : "open error");
    if (db) sqlite3_close(db);
    if (err) *err = msg;
    if (out_generic) {
      gen.error = msg;
      *out_generic = std::move(gen);
    }
    return false;
  }

  const auto tables = index_sqlite_tables(db);
  std::unordered_set<std::string> known_slot_cols;
  for (const auto& s : cars::upgrade_slots()) known_slot_cols.insert(to_lower_ascii(s.column));
  known_slot_cols.insert("wheelstyle");

  std::unordered_map<int64_t, Fm3ManufacturerAffinity> aff_by_make;

  // 2a. Career_Garage (including Lvl / XP for FM3 Car Level & Manufacturer Affinity)
  if (auto it = tables.find("career_garage"); it != tables.end()) {
    const std::string sql = "SELECT * FROM " + quote_id(it->second);
    sqlite3_stmt* st = nullptr;
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
      const int c_id = find_col_ci(st, {"Id", "ID", "GarageId"});
      const int c_car = find_col_ci(st, {"CarId", "CarID", "Ordinal"});
      const int c_pi = find_col_ci(st, {"PerformanceIndex", "PI"});
      const int c_cls = find_col_ci(st, {"ClassId", "ClassID"});
      const int c_col = find_col_ci(st, {"ColorIndex", "ColourIndex", "Color"});
      const int c_pval = find_col_ci(st, {"PartsValue", "UpgradesValue"});
      const int c_lvl = find_col_ci(st, {"Lvl", "CarLevel", "Level"});
      const int c_xp = find_col_ci(st, {"XP", "CarXP", "Xp"});
      const int c_make = find_col_ci(st, {"MakeId", "MakeID", "CarMakeId"});
      const int ncol = sqlite3_column_count(st);

      while (sqlite3_step(st) == SQLITE_ROW) {
        garage::Car car;
        car.id = stmt_i64(st, c_id, static_cast<int64_t>(out_career.garage.cars.size() + 1));
        car.car_id = stmt_i64(st, c_car, 0);
        car.performance_index = stmt_f64(st, c_pi, 0.25);
        car.class_id = static_cast<int>(stmt_i64(st, c_cls, 0));
        car.colour = static_cast<int>(stmt_i64(st, c_col, 0));
        car.parts_value = stmt_i64(st, c_pval, 0);

        for (int ci = 0; ci < ncol; ++ci) {
          const char* cn = sqlite3_column_name(st, ci);
          if (!cn) continue;
          const std::string col_name(cn);
          const std::string low = to_lower_ascii(col_name);
          if (known_slot_cols.count(low)) {
            if (sqlite3_column_type(st, ci) != SQLITE_NULL) {
              car.slots[col_name] = sqlite3_column_int64(st, ci);
            }
          } else if (low.rfind("tuning_", 0) == 0 && sqlite3_column_type(st, ci) != SQLITE_NULL) {
            const double val = sqlite3_column_double(st, ci);
            std::ostringstream kv;
            kv.imbue(std::locale::classic());
            kv << col_name << "=" << val;
            if (!garage::parse_tune_token(kv.str(), car.tune)) {
              if (low == "tuning_finaldrive" || low == "tuning_finaldriveratio") {
                car.tune.final_drive = val;
              } else if (col_name.size() > 7) {
                std::string camel = "Tuning_" + col_name.substr(7);
                camel[7] = static_cast<char>(std::tolower(static_cast<unsigned char>(camel[7])));
                std::ostringstream kv2;
                kv2.imbue(std::locale::classic());
                kv2 << camel << "=" << val;
                garage::parse_tune_token(kv2.str(), car.tune);
              }
            }
          }
        }

        if (car.id > out_career.garage.last_id) out_career.garage.last_id = car.id;
        out_career.garage.cars.push_back(car);

        // FM3 Car Level (1..5) & XP from Career_Garage.Lvl / XP.
        const int car_lvl = std::clamp<int>(static_cast<int>(stmt_i64(st, c_lvl, 1)), 1, 5);
        const int64_t car_xp = std::max<int64_t>(0, stmt_i64(st, c_xp, 0));
        const int64_t make_id = stmt_i64(st, c_make, 0);
        Fm3CarProgress cp;
        cp.car_id = car.car_id;
        cp.make_id = make_id;
        cp.level = car_lvl;
        cp.xp = car_xp;
        out_career.car_progress.push_back(cp);

        if (make_id > 0) {
          auto& aff = aff_by_make[make_id];
          aff.make_id = make_id;
          aff.xp += car_xp;
          if (car_lvl >= 2 || car_xp >= 1500) {
            aff.level = std::max(aff.level, car_lvl);
          }
        }
      }
      sqlite3_finalize(st);
    }
  }
  out_career.garage.selected = (career_car > 0 && out_career.garage.find(career_car))
                                   ? career_car
                                   : (out_career.garage.cars.empty() ? 0 : out_career.garage.cars.front().id);
  for (const auto& [_, aff] : aff_by_make) out_career.manufacturer_affinity.push_back(aff);

  // 2b. Career_PurchasedParts
  if (auto it = tables.find("career_purchasedparts"); it != tables.end()) {
    const std::string sql = "SELECT * FROM " + quote_id(it->second);
    sqlite3_stmt* st = nullptr;
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
      const int c_gid = find_col_ci(st, {"GarageId", "GarageID"});
      const int c_penum = find_col_ci(st, {"PartEnum", "PartType"});
      const int c_pid = find_col_ci(st, {"PartId", "PartID"});
      const int c_mfg = find_col_ci(st, {"ManufacturerId", "ManufacturerID", "Manufacturer"});
      const int c_price = find_col_ci(st, {"PricePaid", "Price"});
      while (sqlite3_step(st) == SQLITE_ROW) {
        garage::Bought b;
        b.garage_id = stmt_i64(st, c_gid, 0);
        b.part_enum = static_cast<int>(stmt_i64(st, c_penum, 0));
        b.part_id = stmt_i64(st, c_pid, 0);
        b.manufacturer = stmt_i64(st, c_mfg, 0);
        b.price_paid = stmt_i64(st, c_price, 0);
        out_career.garage.bought.push_back(b);
      }
      sqlite3_finalize(st);
    }
  }

  // 2c. Career_EventResults
  if (auto it = tables.find("career_eventresults"); it != tables.end()) {
    const std::string sql = "SELECT * FROM " + quote_id(it->second);
    sqlite3_stmt* st = nullptr;
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
      const int c_ev = find_col_ci(st, {"EventId", "EventID", "Id"});
      const int c_place = find_col_ci(st, {"BestPlace", "Place", "FinishPosition", "BestFinish"});
      const int c_races = find_col_ci(st, {"RacesCompleted", "NumRacesCompleted"});
      while (sqlite3_step(st) == SQLITE_ROW) {
        Fm3EventProgress ep;
        ep.event_id = stmt_i64(st, c_ev, 0);
        ep.best_place = static_cast<int>(stmt_i64(st, c_place, 0));
        ep.trophy = trophy_for_place(ep.best_place);
        ep.races_completed = std::max(1, static_cast<int>(stmt_i64(st, c_races, 1)));
        ep.total_races = ep.races_completed;
        if (ep.event_id > 0) out_career.event_results.push_back(ep);
      }
      sqlite3_finalize(st);
    }
  }

  // 2d. Career_RaceResults
  if (auto it = tables.find("career_raceresults"); it != tables.end()) {
    const std::string sql = "SELECT * FROM " + quote_id(it->second);
    sqlite3_stmt* st = nullptr;
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
      const int c_rid = find_col_ci(st, {"RaceId", "RaceID", "Id"});
      const int c_place = find_col_ci(st, {"BestPlace", "Place", "FinishPosition", "BestFinish"});
      while (sqlite3_step(st) == SQLITE_ROW) {
        const int64_t rid = stmt_i64(st, c_rid, 0);
        const int place = static_cast<int>(stmt_i64(st, c_place, 0));
        if (rid > 0) out_career.race_results.emplace_back(rid, place);
      }
      sqlite3_finalize(st);
    }
  }

  sqlite3_close(db);

  // 3. Populate generic ProfileImportResult as well.
  gen.ok = true;
  gen.garage = out_career.garage;
  gen.save.career_started = true;
  gen.save.owned_garage = true;
  gen.save.credits = out_career.credits;
  gen.save.total_winnings = out_career.total_winnings;
  gen.save.driver_xp = static_cast<int>(std::clamp<int64_t>(out_career.driver_xp, 0, 2000000000LL));
  gen.save.level = out_career.driver_level;
  gen.save.num_races = static_cast<int>(out_career.stats.num_races);
  gen.save.num_victories = static_cast<int>(out_career.stats.num_victories);
  gen.save.num_podiums = static_cast<int>(out_career.stats.num_podiums);
  gen.save.total_distance = out_career.stats.total_distance_m;
  gen.save.top_speed = out_career.stats.top_speed_ms;
  for (const auto& c : out_career.garage.cars) {
    gen.save.garage.push_back(static_cast<int>(c.car_id));
  }
  for (const auto& ep : out_career.event_results) {
    gen.save.event_results.emplace_back(ep.event_id, ep.best_place);
  }
  gen.save.race_results = out_career.race_results;
  gen.notes.push_back("Imported FM3 profile read-only (" + std::to_string(out_career.garage.cars.size()) +
                      " garage cars, " + std::to_string(out_career.garage.bought.size()) + " parts, " +
                      std::to_string(out_career.event_results.size()) + " events, " +
                      std::to_string(out_career.race_results.size()) + " races)");

  if (out_generic) *out_generic = std::move(gen);
  return true;
}

profile::ProfileImportResult Fm3ProfileImporter::import_read_only(const fs::path& export_dir) const {
  Fm3CareerSave career;
  profile::ProfileImportResult res;
  std::string err;
  if (!import_fm3_career(export_dir, career, &res, &err)) {
    res.ok = false;
    if (res.error.empty()) res.error = err;
  }
  return res;
}

}  // namespace shift::games::fm3
