#include "games/fh2/fh2_catalog.h"

#include <sqlite3.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <unordered_map>

namespace shift::games::fh2 {
namespace {

std::string lower_ascii(std::string_view s) {
  std::string out;
  out.reserve(s.size());
  for (unsigned char c : s) out.push_back(static_cast<char>(std::tolower(c)));
  return out;
}

std::string sanitize_key(std::string_view s) {
  std::string out;
  out.reserve(s.size());
  for (unsigned char c : s) {
    if (std::isalnum(c)) {
      out.push_back(static_cast<char>(std::tolower(c)));
    } else if (c == ' ' || c == '-' || c == '_') {
      if (!out.empty() && out.back() != '_') out.push_back('_');
    }
  }
  while (!out.empty() && out.back() == '_') out.pop_back();
  return out;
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

std::string col_text(sqlite3_stmt* st, int idx) {
  if (idx < 0 || sqlite3_column_type(st, idx) == SQLITE_NULL) return {};
  const unsigned char* t = sqlite3_column_text(st, idx);
  return t ? reinterpret_cast<const char*>(t) : std::string{};
}

int64_t col_i64(sqlite3_stmt* st, int idx, int64_t fallback = 0) {
  if (idx < 0 || sqlite3_column_type(st, idx) == SQLITE_NULL) return fallback;
  return sqlite3_column_int64(st, idx);
}

double col_f64(sqlite3_stmt* st, int idx, double fallback = 0.0) {
  if (idx < 0 || sqlite3_column_type(st, idx) == SQLITE_NULL) return fallback;
  return sqlite3_column_double(st, idx);
}

struct SqliteGuard {
  sqlite3* db = nullptr;
  ~SqliteGuard() {
    if (db) sqlite3_close(db);
  }
};

struct StmtGuard {
  sqlite3_stmt* st = nullptr;
  ~StmtGuard() {
    if (st) sqlite3_finalize(st);
  }
};

struct ColSelector {
  std::unordered_map<std::string, std::string> avail;  // lower -> exact
  std::vector<std::string> selected;
  std::unordered_map<std::string, int> index_by_lower;

  explicit ColSelector(const std::vector<std::string>& cols) {
    for (const auto& c : cols) avail[lower_ascii(c)] = c;
  }

  int pick(std::initializer_list<std::string_view> candidates) {
    for (std::string_view cand : candidates) {
      const std::string low = lower_ascii(cand);
      auto it = avail.find(low);
      if (it == avail.end()) continue;
      auto ex = index_by_lower.find(low);
      if (ex != index_by_lower.end()) return ex->second;
      const int idx = static_cast<int>(selected.size());
      selected.push_back(it->second);
      index_by_lower[low] = idx;
      return idx;
    }
    return -1;
  }

  std::string build_select(std::string_view table) const {
    if (selected.empty()) return {};
    std::string sql = "SELECT ";
    for (size_t i = 0; i < selected.size(); ++i) {
      if (i > 0) sql += ", ";
      sql += quote_id(selected[i]);
    }
    sql += " FROM " + quote_id(table);
    return sql;
  }
};

std::vector<std::string> list_table_columns(sqlite3* db, std::string_view table) {
  std::vector<std::string> out;
  StmtGuard sg;
  const std::string sql = "PRAGMA table_info(" + quote_id(table) + ")";
  if (sqlite3_prepare_v2(db, sql.c_str(), -1, &sg.st, nullptr) != SQLITE_OK) return out;
  while (sqlite3_step(sg.st) == SQLITE_ROW) {
    const unsigned char* t = sqlite3_column_text(sg.st, 1);
    if (t) out.emplace_back(reinterpret_cast<const char*>(t));
  }
  return out;
}

bool deserialize_db(sqlite3* db, std::span<const uint8_t> bytes, std::string* error) {
  if (bytes.empty()) {
    if (error) *error = "empty SQLite bytes";
    return false;
  }
  auto* copy = static_cast<unsigned char*>(sqlite3_malloc64(bytes.size()));
  if (!copy) {
    if (error) *error = "sqlite3_malloc64 failed";
    return false;
  }
  std::memcpy(copy, bytes.data(), bytes.size());
  const int rc = sqlite3_deserialize(db, "main", copy, static_cast<sqlite3_int64>(bytes.size()),
                                     static_cast<sqlite3_int64>(bytes.size()),
                                     SQLITE_DESERIALIZE_FREEONCLOSE | SQLITE_DESERIALIZE_RESIZEABLE);
  if (rc != SQLITE_OK) {
    if (error) *error = std::string("sqlite3_deserialize: ") + sqlite3_errmsg(db);
    return false;
  }
  return true;
}

// Lightweight clean-room XML tag & attribute scanner for FH2 gamemodes XML files.
struct XmlTag {
  std::string name;  // lowercased
  std::unordered_map<std::string, std::string> attrs;  // lowercased key -> value

  std::string attr(std::initializer_list<std::string_view> names, std::string_view fallback = {}) const {
    for (std::string_view n : names) {
      auto it = attrs.find(lower_ascii(n));
      if (it != attrs.end()) return it->second;
    }
    return std::string(fallback);
  }

  double attr_f64(std::initializer_list<std::string_view> names, double fallback = 0.0) const {
    const std::string v = attr(names);
    if (v.empty()) return fallback;
    char* end = nullptr;
    const double d = std::strtod(v.c_str(), &end);
    return (end != v.c_str() && std::isfinite(d)) ? d : fallback;
  }

  int64_t attr_i64(std::initializer_list<std::string_view> names, int64_t fallback = 0) const {
    const std::string v = attr(names);
    if (v.empty()) return fallback;
    char* end = nullptr;
    const long long val = std::strtoll(v.c_str(), &end, 10);
    return (end != v.c_str()) ? static_cast<int64_t>(val) : fallback;
  }
};

std::vector<XmlTag> scan_xml_tags(std::string_view xml) {
  std::vector<XmlTag> tags;
  size_t i = 0;
  const size_t n = xml.size();
  while (i < n) {
    const size_t lt = xml.find('<', i);
    if (lt == std::string_view::npos) break;
    if (lt + 1 >= n) break;
    if (xml[lt + 1] == '!') {
      if (lt + 3 < n && xml[lt + 2] == '-' && xml[lt + 3] == '-') {
        const size_t end_c = xml.find("-->", lt + 4);
        i = (end_c == std::string_view::npos) ? n : end_c + 3;
        continue;
      }
      const size_t gt = xml.find('>', lt + 2);
      i = (gt == std::string_view::npos) ? n : gt + 1;
      continue;
    }
    if (xml[lt + 1] == '?' || xml[lt + 1] == '/') {
      const size_t gt = xml.find('>', lt + 2);
      i = (gt == std::string_view::npos) ? n : gt + 1;
      continue;
    }

    size_t p = lt + 1;
    while (p < n && std::isspace(static_cast<unsigned char>(xml[p]))) ++p;
    const size_t name_start = p;
    while (p < n && !std::isspace(static_cast<unsigned char>(xml[p])) && xml[p] != '>' && xml[p] != '/') ++p;
    if (p == name_start) {
      i = p + 1;
      continue;
    }

    XmlTag tag;
    tag.name = lower_ascii(xml.substr(name_start, p - name_start));

    while (p < n) {
      while (p < n && std::isspace(static_cast<unsigned char>(xml[p]))) ++p;
      if (p >= n || xml[p] == '>') {
        if (p < n) ++p;
        break;
      }
      if (xml[p] == '/') {
        const size_t gt = xml.find('>', p);
        p = (gt == std::string_view::npos) ? n : gt + 1;
        break;
      }
      const size_t k_start = p;
      while (p < n && xml[p] != '=' && !std::isspace(static_cast<unsigned char>(xml[p])) && xml[p] != '>' &&
             xml[p] != '/') {
        ++p;
      }
      const std::string key = lower_ascii(xml.substr(k_start, p - k_start));
      while (p < n && std::isspace(static_cast<unsigned char>(xml[p]))) ++p;
      if (p < n && xml[p] == '=') {
        ++p;
        while (p < n && std::isspace(static_cast<unsigned char>(xml[p]))) ++p;
        if (p < n && (xml[p] == '"' || xml[p] == '\'')) {
          const char q = xml[p++];
          const size_t v_start = p;
          while (p < n && xml[p] != q) ++p;
          tag.attrs[key] = std::string(xml.substr(v_start, p - v_start));
          if (p < n && xml[p] == q) ++p;
        } else {
          const size_t v_start = p;
          while (p < n && !std::isspace(static_cast<unsigned char>(xml[p])) && xml[p] != '>' && xml[p] != '/') ++p;
          tag.attrs[key] = std::string(xml.substr(v_start, p - v_start));
        }
      }
    }
    tags.push_back(std::move(tag));
    i = p;
  }
  return tags;
}

bool parse_vec3_attr(std::string_view text, std::array<double, 3>& out) {
  if (text.empty()) return false;
  std::string norm(text);
  for (char& c : norm) {
    if (c == ',' || c == ';' || c == '(' || c == ')') c = ' ';
  }
  char* p = norm.data();
  char* end = nullptr;
  double v[3] = {0.0, 0.0, 0.0};
  int count = 0;
  for (int k = 0; k < 3; ++k) {
    while (*p && std::isspace(static_cast<unsigned char>(*p))) ++p;
    if (!*p) break;
    v[k] = std::strtod(p, &end);
    if (end == p) break;
    p = end;
    ++count;
  }
  if (count == 2) {
    out = {v[0], 0.0, v[1]};
    return true;
  }
  if (count == 3) {
    out = {v[0], v[1], v[2]};
    return true;
  }
  return false;
}

Fh2BucketListObjective parse_bucket_objective(std::string_view text, int index_fallback) {
  const std::string low = lower_ascii(text);
  if (low.find("speed") != std::string::npos || low.find("trap") != std::string::npos) {
    return Fh2BucketListObjective::kSpeed;
  }
  if (low.find("skill") != std::string::npos || low.find("score") != std::string::npos) {
    return Fh2BucketListObjective::kSkillScore;
  }
  if (low.find("drift") != std::string::npos) {
    return Fh2BucketListObjective::kDrift;
  }
  if (low.find("near") != std::string::npos || low.find("miss") != std::string::npos) {
    return Fh2BucketListObjective::kNearMiss;
  }
  if (low.find("time") != std::string::npos || low.find("dest") != std::string::npos ||
      low.find("a2b") != std::string::npos) {
    return Fh2BucketListObjective::kTimeToDestination;
  }
  return static_cast<Fh2BucketListObjective>(index_fallback % 5);
}

std::string read_xml_from_zip_or_vfs(const shift::vfs::VirtualFileSystem& vfs,
                                     const shift::vfs::StreamingZipArchive* zip, std::string_view basename,
                                     std::string_view loose_prefix, std::string* matched_name = nullptr) {
  std::vector<uint8_t> bytes;
  if (zip && zip->is_open()) {
    std::string member;
    if (zip->find_by_basename(basename, member) && zip->read_member(member, bytes)) {
      if (matched_name) *matched_name = member;
      return std::string(bytes.begin(), bytes.end());
    }
  }
  const std::string loose_a = std::string(loose_prefix) + "/" + std::string(basename);
  if (vfs.read_file(loose_a, bytes)) {
    if (matched_name) *matched_name = loose_a;
    return std::string(bytes.begin(), bytes.end());
  }
  const std::string loose_b = std::string(loose_prefix) + "/anthem/" + std::string(basename);
  if (vfs.read_file(loose_b, bytes)) {
    if (matched_name) *matched_name = loose_b;
    return std::string(bytes.begin(), bytes.end());
  }
  return {};
}

void parse_destination_xml(std::string_view xml, std::vector<Fh2DestinationHub>& hubs) {
  const auto tags = scan_xml_tags(xml);
  int64_t next_id = 1;
  for (const auto& h : hubs) next_id = std::max(next_id, h.id + 1);

  for (const auto& t : tags) {
    if (t.name != "destination" && t.name != "hub" && t.name != "destinationhub" && t.name != "area" &&
        t.name != "destinationarea" && t.name != "location") {
      continue;
    }
    const std::string name = t.attr({"name", "displayname", "id", "hubname", "areaname"});
    if (name.empty()) continue;
    const std::string key = sanitize_key(name);
    if (key.empty()) continue;

    std::array<double, 3> pos{0.0, 0.0, 0.0};
    bool has_pos = parse_vec3_attr(t.attr({"pos", "position", "center", "centre", "location"}), pos);
    if (!has_pos && (t.attrs.count("x") || t.attrs.count("z"))) {
      pos = {t.attr_f64({"x"}, 0.0), t.attr_f64({"y"}, 0.0), t.attr_f64({"z"}, 0.0)};
      has_pos = true;
    }
    const double radius = t.attr_f64({"radius", "triggerradius"}, 140.0);

    Fh2DestinationHub* existing = nullptr;
    for (auto& h : hubs) {
      if (h.key == key || lower_ascii(h.display_name) == lower_ascii(name)) {
        existing = &h;
        break;
      }
    }
    if (existing) {
      if (has_pos) existing->position = pos;
      if (radius > 5.0) existing->radius_m = radius;
    } else {
      Fh2DestinationHub h;
      h.id = t.attr_i64({"id", "hubid"}, next_id++);
      h.key = key;
      h.display_name = name;
      h.position = pos;
      h.radius_m = std::max(25.0, radius);
      h.is_festival_central = (key.find("nice") != std::string::npos || key.find("festival") != std::string::npos);
      hubs.push_back(std::move(h));
    }
  }
}

void parse_bucket_xml(std::string_view xml, std::vector<Fh2BucketListDef>& out) {
  const auto tags = scan_xml_tags(xml);
  int next_id = 1;
  for (const auto& b : out) next_id = std::max(next_id, b.id + 1);

  for (const auto& t : tags) {
    if (t.name != "bucket" && t.name != "bucketlist" && t.name != "challenge" && t.name != "activation" &&
        t.name != "bucketentry" && t.name != "location") {
      continue;
    }
    const int id = static_cast<int>(t.attr_i64({"id", "index", "challengeid", "bucketid"}, next_id));
    const std::string name = t.attr({"name", "title", "id"}, "Bucket List #" + std::to_string(id));
    const std::string hero = t.attr({"car", "herocar", "carmedia", "vehicle"}, "");
    std::array<double, 3> start_pos{0.0, 0.0, 0.0};
    std::array<double, 3> end_pos{0.0, 0.0, 0.0};
    bool has_start = parse_vec3_attr(t.attr({"start", "startpos", "pos", "position"}), start_pos);
    if (!has_start && (t.attrs.count("x") || t.attrs.count("startx"))) {
      start_pos = {t.attr_f64({"startx", "x"}, 0.0), t.attr_f64({"starty", "y"}, 0.0),
                   t.attr_f64({"startz", "z"}, 0.0)};
      has_start = true;
    }
    bool has_end = parse_vec3_attr(t.attr({"end", "endpos", "destination", "dest"}), end_pos);
    if (!has_end && (t.attrs.count("endx") || t.attrs.count("endz"))) {
      end_pos = {t.attr_f64({"endx"}, start_pos[0] + 500.0), t.attr_f64({"endy"}, start_pos[1]),
                 t.attr_f64({"endz"}, start_pos[2] + 500.0)};
      has_end = true;
    }
    if (!has_start && hero.empty() && t.attrs.size() < 2) continue;

    Fh2BucketListDef* existing = nullptr;
    for (auto& b : out) {
      if (b.id == id) {
        existing = &b;
        break;
      }
    }
    if (existing) {
      if (has_start) existing->start_pos = start_pos;
      if (has_end) existing->end_pos = end_pos;
      if (!hero.empty()) existing->hero_car_media = hero;
      const double rad = t.attr_f64({"radius", "triggerradius"}, 0.0);
      if (rad > 1.0) existing->trigger_radius_m = rad;
    } else {
      Fh2BucketListDef def;
      def.id = id;
      def.name = name;
      def.hero_car_media = hero.empty() ? "LAM_Huracan_14" : hero;
      def.start_pos = start_pos;
      def.end_pos = has_end ? end_pos : std::array<double, 3>{start_pos[0] + 600.0, start_pos[1], start_pos[2]};
      def.trigger_radius_m = std::max(10.0, t.attr_f64({"radius", "triggerradius"}, 25.0));
      def.objective = parse_bucket_objective(t.attr({"objective", "type", "mode"}), id - 1);
      def.target_value = t.attr_f64({"target", "targetvalue", "goal"}, 120.0);
      def.time_limit_s = std::max(15.0, t.attr_f64({"timelimit", "time", "duration"}, 120.0));
      out.push_back(std::move(def));
      next_id = std::max(next_id, id + 1);
    }
  }
}

void parse_barnfinds_xml(std::string_view xml, std::vector<Fh2BarnFindDef>& barns) {
  const auto tags = scan_xml_tags(xml);
  int next_id = static_cast<int>(barns.size());
  for (const auto& t : tags) {
    if (t.name != "barnfind" && t.name != "barn" && t.name != "activity") continue;
    const std::string key = sanitize_key(t.attr({"name", "id", "gameplayid"}, "barnfind_" + std::to_string(next_id)));
    if (key.empty()) continue;
    std::array<double, 3> pos{0.0, 0.0, 0.0};
    bool has_pos = parse_vec3_attr(t.attr({"pos", "position"}), pos);
    if (!has_pos && (t.attrs.count("x") || t.attrs.count("z"))) {
      pos = {t.attr_f64({"x"}, 0.0), t.attr_f64({"y"}, 0.0), t.attr_f64({"z"}, 0.0)};
      has_pos = true;
    }
    const int64_t car_id = t.attr_i64({"carid", "unlockcar", "car"}, 0);
    const std::string car_media = t.attr({"carmedia", "carname", "vehicle"});
    const double radius = t.attr_f64({"radius", "triggerradius"}, 18.0);
    const double hint_r = t.attr_f64({"hintradius", "rumourradius", "rx"}, 250.0);

    Fh2BarnFindDef* existing = nullptr;
    for (auto& b : barns) {
      if (b.key == key || (car_id > 0 && b.car_id == car_id)) {
        existing = &b;
        break;
      }
    }
    if (existing) {
      if (has_pos) {
        existing->position = pos;
        existing->rumour_center = pos;
      }
      if (car_id > 0) existing->car_id = car_id;
      if (!car_media.empty()) existing->car_media = car_media;
      existing->trigger_radius_m = std::max(8.0, radius);
      existing->rumour_radius_m = std::max(50.0, hint_r);
    } else if (has_pos || car_id > 0 || !car_media.empty()) {
      Fh2BarnFindDef b;
      b.id = next_id++;
      b.key = key;
      b.car_id = car_id > 0 ? car_id : (7000 + b.id);
      b.car_media = car_media.empty() ? ("FH2_BarnCar_" + std::to_string(b.id + 1)) : car_media;
      b.car_name = b.car_media;
      b.position = pos;
      b.rumour_center = pos;
      b.trigger_radius_m = std::max(8.0, radius);
      b.rumour_radius_m = std::max(50.0, hint_r);
      b.restore_distance_m = std::max(1000.0, t.attr_f64({"restoredistance", "distancemax"}, 8000.0));
      barns.push_back(std::move(b));
    }
  }
}

void parse_fallback_speed_xml(std::string_view trap_xml, std::string_view zone_xml,
                              freeroam::SpeedActivitiesData& out) {
  if (!trap_xml.empty() && out.traps.empty()) {
    int sb_id = 201;
    for (const auto& t : scan_xml_tags(trap_xml)) {
      if (t.name != "speedcamera" && t.name != "trap" && t.name != "activity" && t.name != "camera") continue;
      const std::string id = t.attr({"id", "name", "gameplayid"});
      if (id.empty()) continue;
      std::array<double, 3> pos{0.0, 0.0, 0.0};
      if (!parse_vec3_attr(t.attr({"pos", "position"}), pos)) {
        pos = {t.attr_f64({"x"}, sb_id * 100.0), t.attr_f64({"y"}, 0.0), t.attr_f64({"z"}, 0.0)};
      }
      freeroam::SpeedTrapDef trap;
      trap.id = lower_ascii(id);
      trap.display_name = t.attr({"displayname", "label", "name"}, id);
      trap.scoreboard_id = static_cast<int>(t.attr_i64({"scoreboardid", "leaderboardid"}, sb_id++));
      trap.min_speed_mph = t.attr_f64({"minspeed", "minspeedmph"}, 30.0);
      trap.gate.center = pos;
      trap.gate.left = {pos[0] - 8.0, pos[1], pos[2]};
      trap.gate.right = {pos[0] + 8.0, pos[1], pos[2]};
      trap.gate.width = 16.0;
      out.traps.push_back(std::move(trap));
    }
  }
  if (!zone_xml.empty() && out.zones.empty()) {
    int sb_id = 101;
    for (const auto& t : scan_xml_tags(zone_xml)) {
      if (t.name != "averagespeed" && t.name != "speedzone" && t.name != "zone" && t.name != "activity") continue;
      const std::string id = t.attr({"id", "name", "gameplayid"});
      if (id.empty()) continue;
      std::array<double, 3> p1{0.0, 0.0, 0.0};
      std::array<double, 3> p2{0.0, 0.0, 400.0};
      if (!parse_vec3_attr(t.attr({"start", "gate1", "pos1"}), p1)) {
        p1 = {t.attr_f64({"x1", "x"}, sb_id * 120.0), 0.0, t.attr_f64({"z1", "z"}, 0.0)};
      }
      if (!parse_vec3_attr(t.attr({"end", "gate2", "pos2"}), p2)) {
        p2 = {t.attr_f64({"x2"}, p1[0]), 0.0, t.attr_f64({"z2"}, p1[2] + 400.0)};
      }
      freeroam::SpeedZoneDef zone;
      zone.id = lower_ascii(id);
      zone.display_name = t.attr({"displayname", "label", "name"}, id);
      zone.scoreboard_id = static_cast<int>(t.attr_i64({"scoreboardid", "leaderboardid"}, sb_id++));
      zone.min_speed_mph = t.attr_f64({"minspeed", "minspeedmph"}, 30.0);
      zone.gate1.center = p1;
      zone.gate1.left = {p1[0] - 8.0, p1[1], p1[2]};
      zone.gate1.right = {p1[0] + 8.0, p1[1], p1[2]};
      zone.gate1.width = 16.0;
      zone.gate2.center = p2;
      zone.gate2.left = {p2[0] - 8.0, p2[1], p2[2]};
      zone.gate2.right = {p2[0] + 8.0, p2[1], p2[2]};
      zone.gate2.width = 16.0;
      zone.midpoint = {(p1[0] + p2[0]) * 0.5, (p1[1] + p2[1]) * 0.5, (p1[2] + p2[2]) * 0.5};
      zone.corridor_distance_m = std::hypot(p2[0] - p1[0], p2[2] - p1[2]);
      out.zones.push_back(std::move(zone));
    }
  }
}

void load_sqlite_tables(sqlite3* db, Fh2Catalog& cat) {
  std::unordered_map<std::string, std::string> tables;
  {
    StmtGuard sg;
    if (sqlite3_prepare_v2(db, "SELECT name FROM sqlite_master WHERE type='table'", -1, &sg.st, nullptr) ==
        SQLITE_OK) {
      while (sqlite3_step(sg.st) == SQLITE_ROW) {
        const unsigned char* t = sqlite3_column_text(sg.st, 0);
        if (t) {
          std::string name(reinterpret_cast<const char*>(t));
          tables[lower_ascii(name)] = name;
        }
      }
    }
  }

  auto find_table = [&](std::string_view name) -> std::string {
    auto it = tables.find(lower_ascii(name));
    if (it == tables.end()) return {};
    cat.stats.found_tables.push_back(it->second);
    ++cat.stats.db_tables_found;
    return it->second;
  };

  // 1. RoadTripLocations -> Destination Hubs
  if (const std::string tbl = find_table("RoadTripLocations"); !tbl.empty()) {
    ColSelector sel(list_table_columns(db, tbl));
    const int c_id = sel.pick({"Id", "LocationId", "RoadTripLocationId"});
    const int c_name = sel.pick({"DisplayName", "Name", "LocationName", "MediaName", "StringId"});
    const int c_x = sel.pick({"PosX", "X", "WorldX"});
    const int c_y = sel.pick({"PosY", "Y", "WorldY"});
    const int c_z = sel.pick({"PosZ", "Z", "WorldZ"});
    const int c_rad = sel.pick({"Radius", "TriggerRadius"});
    const std::string sql = sel.build_select(tbl);
    StmtGuard sg;
    if (!sql.empty() && sqlite3_prepare_v2(db, sql.c_str(), -1, &sg.st, nullptr) == SQLITE_OK) {
      int64_t seq = 1;
      while (sqlite3_step(sg.st) == SQLITE_ROW) {
        Fh2DestinationHub hub;
        hub.id = col_i64(sg.st, c_id, seq);
        hub.display_name = col_text(sg.st, c_name);
        if (hub.display_name.empty()) hub.display_name = "Destination " + std::to_string(hub.id);
        hub.key = sanitize_key(hub.display_name);
        hub.position = {col_f64(sg.st, c_x, 0.0), col_f64(sg.st, c_y, 0.0), col_f64(sg.st, c_z, 0.0)};
        hub.radius_m = std::max(30.0, col_f64(sg.st, c_rad, 140.0));
        hub.is_festival_central = (hub.key.find("nice") != std::string::npos || seq == 1);
        cat.hubs.push_back(std::move(hub));
        ++seq;
      }
    }
  }

  // 2. RoadTrips
  if (const std::string tbl = find_table("RoadTrips"); !tbl.empty()) {
    ColSelector sel(list_table_columns(db, tbl));
    const int c_id = sel.pick({"Id", "RoadTripId"});
    const int c_name = sel.pick({"Name", "DisplayName", "RoadTripName"});
    const int c_dest = sel.pick({"DestinationLocationId", "LocationId", "DestinationId", "HubId"});
    const int c_order = sel.pick({"OrderIndex", "Sequence", "SortOrder", "Order"});
    const int c_set = sel.pick({"DestinationEventSetId", "EventSetId"});
    const std::string sql = sel.build_select(tbl);
    StmtGuard sg;
    if (!sql.empty() && sqlite3_prepare_v2(db, sql.c_str(), -1, &sg.st, nullptr) == SQLITE_OK) {
      int order_seq = 0;
      while (sqlite3_step(sg.st) == SQLITE_ROW) {
        Fh2RoadTripDef rt;
        rt.id = col_i64(sg.st, c_id, order_seq + 1);
        rt.name = col_text(sg.st, c_name);
        if (rt.name.empty()) rt.name = "Road Trip " + std::to_string(rt.id);
        rt.destination_hub_id = col_i64(sg.st, c_dest, order_seq + 1);
        rt.order_index = static_cast<int>(col_i64(sg.st, c_order, order_seq));
        rt.event_set_id = col_i64(sg.st, c_set, rt.id);
        cat.road_trips.push_back(std::move(rt));
        ++order_seq;
      }
    }
  }

  // 3. CarBuckets
  if (const std::string tbl = find_table("CarBuckets"); !tbl.empty()) {
    ColSelector sel(list_table_columns(db, tbl));
    const int c_id = sel.pick({"Id", "CarBucketId", "BucketId"});
    const int c_name = sel.pick({"Name", "DisplayName", "BucketName", "Description"});
    const int c_val = sel.pick({"RestrictionValue", "Value", "Restriction", "Filter"});
    const int c_min_pi = sel.pick({"MinPI", "MinPerformanceIndex"});
    const int c_max_pi = sel.pick({"MaxPI", "MaxPerformanceIndex"});
    const int c_cls = sel.pick({"TargetClass", "CarClassId", "ClassId"});
    const std::string sql = sel.build_select(tbl);
    const auto fh2_rules = shift::data::restriction_rules_fh2();
    StmtGuard sg;
    if (!sql.empty() && sqlite3_prepare_v2(db, sql.c_str(), -1, &sg.st, nullptr) == SQLITE_OK) {
      int64_t seq = 1;
      while (sqlite3_step(sg.st) == SQLITE_ROW) {
        Fh2CarBucketDef b;
        b.id = col_i64(sg.st, c_id, seq);
        b.name = col_text(sg.st, c_name);
        if (b.name.empty()) b.name = "Car Division " + std::to_string(b.id);
        b.restriction_hex = col_text(sg.st, c_val);
        if (!b.restriction_hex.empty()) {
          const auto dec = shift::data::decode_restriction_value(b.restriction_hex, fh2_rules);
          if (dec.ok()) b.restrictions = dec.set;
        }
        b.min_pi = static_cast<int>(col_i64(sg.st, c_min_pi, 100));
        b.max_pi = static_cast<int>(col_i64(sg.st, c_max_pi, 999));
        b.target_class = static_cast<int>(col_i64(sg.st, c_cls, -1));
        cat.car_buckets.push_back(std::move(b));
        ++seq;
      }
    }
  }

  // 4. DestinationEventSets / DestinationEvents / MultiStageSeriesEvents / MultiStageSeriesRaces
  (void)find_table("DestinationEventSets");
  (void)find_table("DestinationEvents");

  if (const std::string tbl = find_table("MultiStageSeriesEvents"); !tbl.empty()) {
    ColSelector sel(list_table_columns(db, tbl));
    const int c_id = sel.pick({"Id", "SeriesId", "EventId", "MultiStageSeriesEventId"});
    const int c_name = sel.pick({"Name", "DisplayName", "SeriesName", "Title"});
    const int c_hub = sel.pick({"DestinationLocationId", "LocationId", "HubId", "DestinationId"});
    const int c_bucket = sel.pick({"CarBucketId", "BucketId"});
    const int c_finale = sel.pick({"IsFinale", "Finale"});
    const int c_cr = sel.pick({"CashPrize", "BonusCredits", "RewardCredits"});
    const int c_xp = sel.pick({"XpPrize", "BonusXp", "RewardXp"});
    const std::string sql = sel.build_select(tbl);
    StmtGuard sg;
    if (!sql.empty() && sqlite3_prepare_v2(db, sql.c_str(), -1, &sg.st, nullptr) == SQLITE_OK) {
      int64_t seq = 1;
      while (sqlite3_step(sg.st) == SQLITE_ROW) {
        Fh2ChampionshipDef ch;
        ch.id = col_i64(sg.st, c_id, seq);
        ch.name = col_text(sg.st, c_name);
        if (ch.name.empty()) ch.name = "Championship " + std::to_string(ch.id);
        ch.hub_id = col_i64(sg.st, c_hub, ((seq - 1) % 6) + 1);
        ch.car_bucket_id = col_i64(sg.st, c_bucket, 0);
        ch.is_finale = (col_i64(sg.st, c_finale, 0) != 0) ||
                       (lower_ascii(ch.name).find("finale") != std::string::npos);
        ch.championship_bonus_credits = col_i64(sg.st, c_cr, ch.is_finale ? 250000 : 45000);
        ch.championship_bonus_xp = static_cast<int>(col_i64(sg.st, c_xp, ch.is_finale ? 25000 : 8000));
        cat.championships.push_back(std::move(ch));
        ++seq;
      }
    }
  }

  if (const std::string tbl = find_table("MultiStageSeriesRaces"); !tbl.empty()) {
    ColSelector sel(list_table_columns(db, tbl));
    const int c_id = sel.pick({"Id", "RaceId", "StageId"});
    const int c_series = sel.pick({"MultiStageSeriesEventId", "SeriesId", "ChampionshipId", "EventId"});
    const int c_idx = sel.pick({"StageIndex", "RaceIndex", "OrderIndex", "Order"});
    const int c_name = sel.pick({"Name", "DisplayName", "RaceName"});
    const int c_type = sel.pick({"RaceType", "Type", "EventType"});
    const int c_laps = sel.pick({"Laps", "NumLaps"});
    const int c_route = sel.pick({"RouteId", "TrackRouteId", "Route"});
    const int c_cr = sel.pick({"CashPrize", "BaseCredits"});
    const int c_xp = sel.pick({"XpPrize", "BaseXp"});
    const std::string sql = sel.build_select(tbl);
    StmtGuard sg;
    if (!sql.empty() && sqlite3_prepare_v2(db, sql.c_str(), -1, &sg.st, nullptr) == SQLITE_OK) {
      int64_t seq = 1;
      while (sqlite3_step(sg.st) == SQLITE_ROW) {
        Fh2RaceStageDef stg;
        stg.id = col_i64(sg.st, c_id, seq);
        stg.championship_id = col_i64(sg.st, c_series, 0);
        stg.stage_index = static_cast<int>(col_i64(sg.st, c_idx, 0));
        stg.name = col_text(sg.st, c_name);
        if (stg.name.empty()) stg.name = "Stage " + std::to_string(stg.stage_index + 1);
        stg.race_type = col_text(sg.st, c_type);
        if (stg.race_type.empty()) stg.race_type = "Sprint";
        stg.laps = std::max(1, static_cast<int>(col_i64(sg.st, c_laps, 3)));
        stg.route_id = static_cast<int>(col_i64(sg.st, c_route, 0));
        stg.base_credits = col_i64(sg.st, c_cr, 15000);
        stg.base_xp = static_cast<int>(col_i64(sg.st, c_xp, 2500));
        for (auto& ch : cat.championships) {
          if (ch.id == stg.championship_id) {
            ch.stages.push_back(stg);
            break;
          }
        }
        ++seq;
      }
    }
  }

  // 5. Perks & NewProfile_PerkUnlock
  std::unordered_map<int, bool> default_unlocked_perks;
  if (const std::string tbl = find_table("NewProfile_PerkUnlock"); !tbl.empty()) {
    ColSelector sel(list_table_columns(db, tbl));
    const int c_pid = sel.pick({"PerkId", "Id"});
    const std::string sql = sel.build_select(tbl);
    StmtGuard sg;
    if (!sql.empty() && sqlite3_prepare_v2(db, sql.c_str(), -1, &sg.st, nullptr) == SQLITE_OK) {
      while (sqlite3_step(sg.st) == SQLITE_ROW) {
        default_unlocked_perks[static_cast<int>(col_i64(sg.st, c_pid, -1))] = true;
      }
    }
  }
  if (const std::string tbl = find_table("Perks"); !tbl.empty()) {
    ColSelector sel(list_table_columns(db, tbl));
    const int c_id = sel.pick({"Id", "PerkId"});
    const int c_row = sel.pick({"Row", "GridRow", "Y"});
    const int c_col = sel.pick({"Col", "Column", "GridCol", "X"});
    const int c_name = sel.pick({"Name", "DisplayName", "PerkName", "Title"});
    const int c_desc = sel.pick({"Description", "Desc"});
    const int c_cost = sel.pick({"Cost", "SkillPointCost", "PointsCost"});
    const std::string sql = sel.build_select(tbl);
    StmtGuard sg;
    if (!sql.empty() && sqlite3_prepare_v2(db, sql.c_str(), -1, &sg.st, nullptr) == SQLITE_OK) {
      int idx = 0;
      while (sqlite3_step(sg.st) == SQLITE_ROW && idx < 25) {
        Fh2PerkDef p;
        const int db_id = static_cast<int>(col_i64(sg.st, c_id, idx));
        p.id = idx;
        p.row = (c_row >= 0) ? std::clamp(static_cast<int>(col_i64(sg.st, c_row, idx / 5)), 0, 4) : (idx / 5);
        p.col = (c_col >= 0) ? std::clamp(static_cast<int>(col_i64(sg.st, c_col, idx % 5)), 0, 4) : (idx % 5);
        p.name = col_text(sg.st, c_name);
        if (p.name.empty()) p.name = "Perk " + std::to_string(idx + 1);
        p.key = sanitize_key(p.name);
        p.description = col_text(sg.st, c_desc);
        p.skill_point_cost = std::max(1, static_cast<int>(col_i64(sg.st, c_cost, 1)));
        p.unlocked_by_default = default_unlocked_perks.count(db_id) > 0 || default_unlocked_perks.count(idx) > 0;
        const std::string low = lower_ascii(p.name + " " + p.description);
        if (low.find("fast travel") != std::string::npos) {
          p.effect = Fh2PerkEffect::kFastTravelAnywhere;
          p.effect_value = 1.0;
        } else if (low.find("upgrade") != std::string::npos || low.find("mechanic") != std::string::npos) {
          p.effect = Fh2PerkEffect::kUpgradeDiscount;
          p.effect_value = 10.0;
        } else if (low.find("autoshow") != std::string::npos || low.find("dealer") != std::string::npos) {
          p.effect = Fh2PerkEffect::kAutoshowDiscount;
          p.effect_value = 10.0;
        } else if (low.find("car meet") != std::string::npos || low.find("showdown") != std::string::npos) {
          p.effect = Fh2PerkEffect::kCarMeetBonus;
          p.effect_value = 1.0;
        } else if (low.find("multiplier") != std::string::npos || low.find("6x") != std::string::npos) {
          p.effect = Fh2PerkEffect::kSkillMultiplierCap;
          p.effect_value = 1.0;
        } else if (low.find("xp") != std::string::npos) {
          p.effect = Fh2PerkEffect::kXpBonus;
          p.effect_value = 0.10;
        } else if (low.find("credit") != std::string::npos || low.find("payout") != std::string::npos) {
          p.effect = Fh2PerkEffect::kCreditsBonus;
          p.effect_value = 0.10;
        }
        cat.perks.push_back(std::move(p));
        ++idx;
      }
    }
  }

  // 6. Wristbands
  if (const std::string tbl = find_table("Wristbands"); !tbl.empty()) {
    ColSelector sel(list_table_columns(db, tbl));
    const int c_id = sel.pick({"Id", "Tier", "WristbandId"});
    const int c_name = sel.pick({"Name", "DisplayName", "Color", "WristbandName"});
    const int c_lvl = sel.pick({"MinLevel", "Level", "RequiredLevel"});
    const int c_xp = sel.pick({"MinXp", "XpRequired", "RequiredXp"});
    const int c_ch = sel.pick({"MinChampionships", "RequiredChampionships"});
    const std::string sql = sel.build_select(tbl);
    StmtGuard sg;
    if (!sql.empty() && sqlite3_prepare_v2(db, sql.c_str(), -1, &sg.st, nullptr) == SQLITE_OK) {
      int idx = 0;
      while (sqlite3_step(sg.st) == SQLITE_ROW) {
        Fh2WristbandDef w;
        w.tier = static_cast<int>(col_i64(sg.st, c_id, idx));
        w.name = col_text(sg.st, c_name);
        if (w.name.empty()) w.name = "Wristband Tier " + std::to_string(w.tier);
        w.min_level = static_cast<int>(col_i64(sg.st, c_lvl, 1 + idx * 10));
        w.min_xp = static_cast<int>(col_i64(sg.st, c_xp, idx * 50000));
        w.min_championships = static_cast<int>(col_i64(sg.st, c_ch, idx));
        cat.wristbands.push_back(std::move(w));
        ++idx;
      }
    }
  }

  // 7. SponsorshipDeals
  if (const std::string tbl = find_table("SponsorshipDeals"); !tbl.empty()) {
    ColSelector sel(list_table_columns(db, tbl));
    const int c_id = sel.pick({"Id", "DealId", "SponsorshipDealId"});
    const int c_name = sel.pick({"Name", "DisplayName", "SponsorName", "Title"});
    const int c_obj = sel.pick({"ObjectiveType", "Objective", "Type"});
    const int c_target = sel.pick({"TargetCount", "Target", "Goal"});
    const int c_cr = sel.pick({"RewardCredits", "CashPrize", "Credits", "Payout"});
    const int c_xp = sel.pick({"RewardXp", "XpPrize", "Xp"});
    const std::string sql = sel.build_select(tbl);
    StmtGuard sg;
    if (!sql.empty() && sqlite3_prepare_v2(db, sql.c_str(), -1, &sg.st, nullptr) == SQLITE_OK) {
      int64_t seq = 1;
      while (sqlite3_step(sg.st) == SQLITE_ROW) {
        Fh2SponsorshipDealDef s;
        s.id = col_i64(sg.st, c_id, seq);
        s.name = col_text(sg.st, c_name);
        if (s.name.empty()) s.name = "Sponsor Deal " + std::to_string(s.id);
        s.objective_type = lower_ascii(col_text(sg.st, c_obj));
        if (s.objective_type.empty()) s.objective_type = "championships";
        s.target_count = std::max(1, static_cast<int>(col_i64(sg.st, c_target, 3)));
        s.reward_credits = col_i64(sg.st, c_cr, 25000);
        s.reward_xp = static_cast<int>(col_i64(sg.st, c_xp, 4000));
        cat.sponsorship_deals.push_back(std::move(s));
        ++seq;
      }
    }
  }

  // 8. BarnfindCars
  if (const std::string tbl = find_table("BarnfindCars"); !tbl.empty()) {
    ColSelector sel(list_table_columns(db, tbl));
    const int c_id = sel.pick({"Id", "BarnfindId", "OrderIndex"});
    const int c_car = sel.pick({"CarId", "DataCarId", "UnlockCarId"});
    const int c_media = sel.pick({"MediaName", "CarMediaName", "CarName"});
    const int c_dist = sel.pick({"RestoreDistance", "UnlockDistance"});
    const std::string sql = sel.build_select(tbl);
    StmtGuard sg;
    if (!sql.empty() && sqlite3_prepare_v2(db, sql.c_str(), -1, &sg.st, nullptr) == SQLITE_OK) {
      int idx = 0;
      while (sqlite3_step(sg.st) == SQLITE_ROW) {
        Fh2BarnFindDef b;
        b.id = idx;
        b.key = "barnfind_" + std::to_string(idx + 1);
        b.car_id = col_i64(sg.st, c_car, 7000 + col_i64(sg.st, c_id, idx + 1));
        b.car_media = col_text(sg.st, c_media);
        if (b.car_media.empty()) b.car_media = "FH2_BarnCar_" + std::to_string(idx + 1);
        b.car_name = b.car_media;
        b.restore_distance_m = std::max(1500.0, col_f64(sg.st, c_dist, 8000.0));
        cat.barn_finds.push_back(std::move(b));
        ++idx;
      }
    }
  }

  // 9. CarChallenges (metadata table presence check)
  (void)find_table("CarChallenges");
}

}  // namespace

bool Fh2Catalog::load_from_vfs(const shift::vfs::VirtualFileSystem& vfs, std::string* error) {
  *this = Fh2Catalog{};

  // 1. Load gamedb.slt if available in VFS.
  static constexpr std::array<std::string_view, 4> kDbPaths = {
      "media/db/gamedb.slt",
      "db/gamedb.slt",
      "media/gamedb.slt",
      "gamedb.slt",
  };
  for (std::string_view p : kDbPaths) {
    std::vector<uint8_t> db_bytes;
    if (vfs.read_file(p, db_bytes) && !db_bytes.empty()) {
      SqliteGuard guard;
      if (sqlite3_open_v2(":memory:", &guard.db, SQLITE_OPEN_READWRITE, nullptr) == SQLITE_OK &&
          deserialize_db(guard.db, db_bytes, error)) {
        stats.used_db = true;
        load_sqlite_tables(guard.db, *this);
      }
      break;
    }
  }

  // 2. Load XMLs from media/gamemodes.zip (or loose media/gamemodes/).
  shift::vfs::StreamingZipArchive gm_zip;
  const bool has_gm_zip = gm_zip.open(vfs, "media/gamemodes.zip", nullptr) ||
                          gm_zip.open(vfs, "gamemodes.zip", nullptr);
  if (has_gm_zip) stats.used_gamemodes_zip = true;
  const shift::vfs::StreamingZipArchive* gm_ptr = has_gm_zip ? &gm_zip : nullptr;

  auto load_gm_xml = [&](std::string_view basename) -> std::string {
    std::string matched;
    std::string text = read_xml_from_zip_or_vfs(vfs, gm_ptr, basename, "media/gamemodes", &matched);
    if (!text.empty()) {
      ++stats.xml_files_loaded;
      stats.loaded_xmls.push_back(matched);
    }
    return text;
  };

  if (const std::string xml = load_gm_xml("Anthem_DestinationAreas.xml"); !xml.empty()) {
    parse_destination_xml(xml, hubs);
  }
  if (const std::string xml = load_gm_xml("Anthem_DestinationHUB.xml"); !xml.empty()) {
    parse_destination_xml(xml, hubs);
  }
  if (const std::string xml = load_gm_xml("Bucket_Challenges_StartEnd_Locations.xml"); !xml.empty()) {
    parse_bucket_xml(xml, bucket_lists);
  }
  if (const std::string xml = load_gm_xml("bucketlist_activations.xml"); !xml.empty()) {
    parse_bucket_xml(xml, bucket_lists);
  }
  if (const std::string xml = load_gm_xml("barnfinds.xml"); !xml.empty()) {
    parse_barnfinds_xml(xml, barn_finds);
  }
  if (const std::string xml = load_gm_xml("named_transforms.xml"); !xml.empty()) {
    (void)freeroam::club::parse_named_transforms(xml, named_locations, nullptr);
  }

  const std::string speed_cam_xml = load_gm_xml("speed_camera.xml");
  const std::string avg_speed_xml = load_gm_xml("average_speed.xml");
  if (!speed_cam_xml.empty() || !avg_speed_xml.empty()) {
    std::vector<uint8_t> gameobjs_bytes;
    std::string gameobjs_xml;
    if (vfs.read_file("media/tracks/anthem/ribbon_00/gameobjs.xml", gameobjs_bytes)) {
      gameobjs_xml.assign(gameobjs_bytes.begin(), gameobjs_bytes.end());
    }
    if (!gameobjs_xml.empty()) {
      (void)freeroam::parse_speed_activities(speed_cam_xml, avg_speed_xml, gameobjs_xml, speed_activities, nullptr);
    }
    parse_fallback_speed_xml(speed_cam_xml, avg_speed_xml, speed_activities);
  }

  // 3. Load media/carchallenges.zip (or loose media/carchallenges/).
  shift::vfs::StreamingZipArchive cc_zip;
  const bool has_cc_zip = cc_zip.open(vfs, "media/carchallenges.zip", nullptr) ||
                          cc_zip.open(vfs, "carchallenges.zip", nullptr);
  if (has_cc_zip) {
    stats.used_carchallenges_zip = true;
    int64_t next_car_id = 1;
    for (const std::string& member : cc_zip.list_members_with_suffix(".xml")) {
      std::vector<uint8_t> bytes;
      if (!cc_zip.read_member(member, bytes) || bytes.empty()) continue;
      std::string xml(bytes.begin(), bytes.end());
      std::vector<freeroam::club::Challenge> parsed;
      if (freeroam::club::parse_challenges(xml, parsed, nullptr) && !parsed.empty()) {
        Fh2CarChallengeEntry entry;
        entry.xml_member = member;
        // Extract car id or media stem from filename like carchallenges_123.xml or carchallenges_lam_huracan_14.xml
        std::string stem = member;
        if (const size_t slash = stem.find_last_of("/\\"); slash != std::string::npos) {
          stem = stem.substr(slash + 1);
        }
        if (stem.size() > 4) stem.resize(stem.size() - 4);
        const std::string low_stem = lower_ascii(stem);
        std::string suffix = stem;
        if (low_stem.rfind("carchallenges_", 0) == 0) {
          suffix = stem.substr(14);
        }
        char* end = nullptr;
        const long long id_val = std::strtoll(suffix.c_str(), &end, 10);
        if (end != suffix.c_str() && *end == '\0' && id_val > 0) {
          entry.car_id = static_cast<int64_t>(id_val);
          entry.car_media = "car_" + suffix;
        } else {
          entry.car_id = next_car_id++;
          entry.car_media = suffix;
        }
        entry.challenges = std::move(parsed);
        car_challenges.push_back(std::move(entry));
        ++stats.xml_files_loaded;
        stats.loaded_xmls.push_back(member);
      }
    }
  } else {
    int64_t next_car_id = 1;
    for (const std::string& vpath : vfs.list_files("media/carchallenges")) {
      if (vpath.size() < 4 || lower_ascii(vpath.substr(vpath.size() - 4)) != ".xml") continue;
      std::vector<uint8_t> bytes;
      if (!vfs.read_file(vpath, bytes) || bytes.empty()) continue;
      std::string xml(bytes.begin(), bytes.end());
      std::vector<freeroam::club::Challenge> parsed;
      if (freeroam::club::parse_challenges(xml, parsed, nullptr) && !parsed.empty()) {
        Fh2CarChallengeEntry entry;
        entry.car_id = next_car_id++;
        entry.car_media = vpath;
        entry.xml_member = vpath;
        entry.challenges = std::move(parsed);
        car_challenges.push_back(std::move(entry));
        ++stats.xml_files_loaded;
        stats.loaded_xmls.push_back(vpath);
      }
    }
  }

  populate_canonical_fallbacks();
  return true;
}

Fh2Catalog Fh2Catalog::make_canonical_fallback() {
  Fh2Catalog cat;
  cat.populate_canonical_fallbacks();
  return cat;
}

void Fh2Catalog::populate_canonical_fallbacks() {
  // 1. Ensure all 6 iconic FH2 Destination Hubs exist.
  struct CanonicalHub {
    int64_t id;
    const char* key;
    const char* name;
    std::array<double, 3> pos;
    bool central;
  };
  static constexpr std::array<CanonicalHub, 6> kCanonicalHubs{{
      {1, "nice", "Nice", {1450.0, 5.0, -900.0}, true},
      {2, "sisteron", "Sisteron", {-1200.0, 12.0, 800.0}, false},
      {3, "montellino", "Montellino", {2100.0, 18.0, 1100.0}, false},
      {4, "castelletto", "Castelletto", {3200.0, 4.0, -400.0}, false},
      {5, "san_giovanni", "San Giovanni", {2650.0, 22.0, 1950.0}, false},
      {6, "saint_martin", "Saint-Martin", {-450.0, 15.0, -1650.0}, false},
  }};
  for (const auto& ch : kCanonicalHubs) {
    if (!find_hub_by_key(ch.key)) {
      Fh2DestinationHub h;
      h.id = ch.id;
      h.key = ch.key;
      h.display_name = ch.name;
      h.position = ch.pos;
      h.radius_m = 140.0;
      h.is_festival_central = ch.central;
      h.road_trip_id = ch.id;
      hubs.push_back(std::move(h));
    }
  }
  if (hubs.size() > 6) {
    // Keep canonical 6 hubs first if extra non-hub areas appeared.
    std::vector<Fh2DestinationHub> ordered;
    for (const auto& ch : kCanonicalHubs) {
      if (const auto* found = find_hub_by_key(ch.key)) ordered.push_back(*found);
    }
    hubs = std::move(ordered);
  }

  if (road_trips.empty()) {
    for (size_t i = 0; i < hubs.size(); ++i) {
      Fh2RoadTripDef rt;
      rt.id = hubs[i].id;
      rt.name = "Road Trip to " + hubs[i].display_name;
      rt.destination_hub_id = hubs[i].id;
      rt.order_index = static_cast<int>(i);
      rt.event_set_id = hubs[i].id;
      road_trips.push_back(std::move(rt));
    }
  }

  // 2. CarBuckets divisions.
  if (car_buckets.empty()) {
    Fh2CarBucketDef modern_supercars;
    modern_supercars.id = 1;
    modern_supercars.name = "Modern Supercars";
    modern_supercars.restrictions.year_min = 2010u;
    modern_supercars.min_pi = 700;
    modern_supercars.max_pi = 999;
    car_buckets.push_back(std::move(modern_supercars));

    Fh2CarBucketDef retro_hatch;
    retro_hatch.id = 2;
    retro_hatch.name = "Retro Hot Hatch";
    retro_hatch.restrictions.year_min = 1980u;
    retro_hatch.restrictions.year_max = 1999u;
    retro_hatch.min_pi = 300;
    retro_hatch.max_pi = 700;
    car_buckets.push_back(std::move(retro_hatch));

    Fh2CarBucketDef classic_rally;
    classic_rally.id = 3;
    classic_rally.name = "Classic Rally";
    classic_rally.restrictions.drive_type = shift::data::kDriveAwd;
    classic_rally.min_pi = 500;
    classic_rally.max_pi = 800;
    car_buckets.push_back(std::move(classic_rally));

    Fh2CarBucketDef hypercars;
    hypercars.id = 4;
    hypercars.name = "Hypercars";
    hypercars.restrictions.value_min = 500000u;
    hypercars.min_pi = 850;
    hypercars.max_pi = 999;
    car_buckets.push_back(std::move(hypercars));

    Fh2CarBucketDef open_class;
    open_class.id = 5;
    open_class.name = "Anything Goes";
    open_class.min_pi = 100;
    open_class.max_pi = 999;
    car_buckets.push_back(std::move(open_class));
  }

  // 3. Championships (at least 1 four-stage championship per hub + Horizon Finale).
  if (championships.empty()) {
    static constexpr std::array<const char*, 4> kStageTypes = {"Circuit", "Sprint", "CrossCountry", "Street"};
    for (size_t i = 0; i < hubs.size(); ++i) {
      Fh2ChampionshipDef ch;
      ch.id = static_cast<int64_t>(i + 1);
      ch.hub_id = hubs[i].id;
      ch.car_bucket_id = car_buckets[i % car_buckets.size()].id;
      ch.name = hubs[i].display_name + " Championship";
      ch.is_finale = false;
      ch.championship_bonus_credits = 45000;
      ch.championship_bonus_xp = 8000;
      for (int s = 0; s < 4; ++s) {
        Fh2RaceStageDef stg;
        stg.id = ch.id * 100 + s + 1;
        stg.championship_id = ch.id;
        stg.stage_index = s;
        stg.name = hubs[i].display_name + " " + kStageTypes[static_cast<size_t>(s)] + " #" + std::to_string(s + 1);
        stg.race_type = kStageTypes[static_cast<size_t>(s)];
        stg.laps = (s == 0) ? 3 : 1;
        stg.route_id = static_cast<int>(stg.id);
        stg.waypoints = {
            hubs[i].position,
            {hubs[i].position[0] + 400.0 * (s + 1), hubs[i].position[1], hubs[i].position[2] + 250.0},
            {hubs[i].position[0] + 800.0 * (s + 1), hubs[i].position[1], hubs[i].position[2] - 150.0},
        };
        ch.stages.push_back(std::move(stg));
      }
      championships.push_back(std::move(ch));
    }
  }
  bool has_finale = false;
  for (auto& ch : championships) {
    if (ch.is_finale) has_finale = true;
    while (ch.stages.size() < 4 && !ch.is_finale) {
      const int idx = static_cast<int>(ch.stages.size());
      Fh2RaceStageDef stg;
      stg.id = ch.id * 100 + idx + 1;
      stg.championship_id = ch.id;
      stg.stage_index = idx;
      stg.name = ch.name + " Stage " + std::to_string(idx + 1);
      stg.race_type = (idx == 0) ? "Circuit" : (idx == 2 ? "CrossCountry" : "Sprint");
      stg.laps = (idx == 0) ? 3 : 1;
      stg.waypoints = {{0.0, 0.0, 0.0}, {600.0, 0.0, 0.0}, {1200.0, 0.0, 400.0}};
      ch.stages.push_back(std::move(stg));
    }
  }
  if (!has_finale) {
    Fh2ChampionshipDef finale;
    finale.id = 999;
    finale.hub_id = hubs.front().id;
    finale.car_bucket_id = car_buckets.back().id;
    finale.name = "Horizon Europe Finale";
    finale.is_finale = true;
    finale.championship_bonus_credits = 250000;
    finale.championship_bonus_xp = 30000;
    Fh2RaceStageDef stg;
    stg.id = 99901;
    stg.championship_id = finale.id;
    stg.stage_index = 0;
    stg.name = "The Horizon Finale";
    stg.race_type = "Sprint";
    stg.laps = 1;
    stg.base_credits = 100000;
    stg.base_xp = 15000;
    for (const auto& h : hubs) stg.waypoints.push_back(h.position);
    finale.stages.push_back(std::move(stg));
    championships.push_back(std::move(finale));
  }

  // 4. 5x5 (25-perk) Perks grid.
  if (perks.size() < 25) {
    struct PerkTemplate {
      const char* key;
      const char* name;
      const char* desc;
      int cost;
      Fh2PerkEffect effect;
      double val;
      bool starter;
    };
    static constexpr std::array<PerkTemplate, 25> kGrid{{
        {"road_warrior", "Road Warrior", "10% bonus XP in road trips.", 3, Fh2PerkEffect::kXpBonus, 0.10, false},
        {"fast_travel_anywhere", "Fast Travel Anywhere", "Fast travel to any road on the map.", 5,
         Fh2PerkEffect::kFastTravelAnywhere, 1.0, false},
        {"skill_master", "Skill Master", "Increases max skill chain multiplier by +1x.", 5,
         Fh2PerkEffect::kSkillMultiplierCap, 1.0, false},
        {"high_roller", "High Roller", "10% bonus credits from races.", 4, Fh2PerkEffect::kCreditsBonus, 0.10, false},
        {"dealership_vip", "Dealership VIP", "10% discount on all Autoshow cars.", 4,
         Fh2PerkEffect::kAutoshowDiscount, 10.0, false},

        {"crowd_pleaser", "Crowd Pleaser", "5% bonus XP from events.", 2, Fh2PerkEffect::kXpBonus, 0.05, false},
        {"skill_surge", "Skill Surge", "Builds skill chain multiplier faster.", 2,
         Fh2PerkEffect::kSkillChainSpeed, 0.25, false},
        {"car_meet_regular", "Car Meet Regular", "Unlocks Car Meet Showdown bonuses.", 2,
         Fh2PerkEffect::kCarMeetBonus, 1.0, false},
        {"mechanic_friend", "Mechanic's Friend", "10% discount on performance upgrades.", 3,
         Fh2PerkEffect::kUpgradeDiscount, 10.0, false},
        {"podium_bonus", "Podium Bonus", "5% extra event credits.", 3, Fh2PerkEffect::kCreditsBonus, 0.05, false},

        {"drift_legend", "Drift Legend", "Boosts drift skill XP.", 2, Fh2PerkEffect::kXpBonus, 0.05, false},
        {"chain_starter", "Chain Starter", "Faster chain start.", 1, Fh2PerkEffect::kSkillChainSpeed, 0.15, false},
        {"horizon_welcome", "Horizon Welcome", "Festival starter perk at center of grid.", 1,
         Fh2PerkEffect::kNone, 0.0, true},
        {"h2h_hustler", "Head-to-Head Hustler", "5% extra credits from challenges.", 1,
         Fh2PerkEffect::kCreditsBonus, 0.05, false},
        {"bargain_hunter", "Bargain Hunter", "5% additional Autoshow discount.", 3,
         Fh2PerkEffect::kAutoshowDiscount, 5.0, false},

        {"clean_racer", "Clean Racer", "5% extra XP for clean racing.", 2, Fh2PerkEffect::kXpBonus, 0.05, false},
        {"wrecking_ball", "Wrecking Ball", "Extra skill chain pace.", 2, Fh2PerkEffect::kSkillChainSpeed, 0.15, false},
        {"tuner_discount", "Tuner Discount", "5% additional upgrade discount.", 2,
         Fh2PerkEffect::kUpgradeDiscount, 5.0, false},
        {"showman", "Showman", "Extra XP from stunts.", 2, Fh2PerkEffect::kXpBonus, 0.05, false},
        {"sponsor_favorite", "Sponsor Favorite", "5% extra credit payouts.", 3,
         Fh2PerkEffect::kCreditsBonus, 0.05, false},

        {"endurance_driver", "Endurance Driver", "5% bonus XP.", 3, Fh2PerkEffect::kXpBonus, 0.05, false},
        {"air_time", "Air Time", "Extra skill pace on jumps.", 3, Fh2PerkEffect::kSkillChainSpeed, 0.15, false},
        {"multiplier_pro", "Multiplier Pro", "+1x extra skill multiplier cap.", 5,
         Fh2PerkEffect::kSkillMultiplierCap, 1.0, false},
        {"collector_bonus", "Collector Bonus", "5% extra credits.", 4, Fh2PerkEffect::kCreditsBonus, 0.05, false},
        {"festival_icon", "Festival Icon", "10% bonus XP across Horizon Europe.", 5,
         Fh2PerkEffect::kXpBonus, 0.10, false},
    }};
    for (int i = static_cast<int>(perks.size()); i < 25; ++i) {
      const auto& tpl = kGrid[static_cast<size_t>(i)];
      Fh2PerkDef p;
      p.id = i;
      p.row = i / 5;
      p.col = i % 5;
      p.key = tpl.key;
      p.name = tpl.name;
      p.description = tpl.desc;
      p.skill_point_cost = tpl.cost;
      p.unlocked_by_default = tpl.starter;
      p.effect = tpl.effect;
      p.effect_value = tpl.val;
      perks.push_back(std::move(p));
    }
  }
  bool any_default = false;
  for (const auto& p : perks) {
    if (p.unlocked_by_default) {
      any_default = true;
      break;
    }
  }
  if (!any_default && perks.size() > 12) perks[12].unlocked_by_default = true;

  // 5. Wristbands (7 tiers).
  if (wristbands.empty()) {
    wristbands = {
        {0, "Yellow Wristband", 1, 0, 0},
        {1, "Green Wristband", 5, 60000, 1},
        {2, "Blue Wristband", 12, 165000, 2},
        {3, "Pink Wristband", 20, 285000, 3},
        {4, "Purple Wristband", 30, 435000, 4},
        {5, "Orange Wristband", 45, 660000, 5},
        {6, "Gold Wristband", 60, 885000, 6},
    };
  }

  // 6. Sponsorship Deals.
  if (sponsorship_deals.empty()) {
    sponsorship_deals = {
        {1, "Riviera Touring Co.", "championships", 1, 25000, 4000},
        {2, "Alpine Skill Syndicate", "skills", 5, 20000, 3500},
        {3, "Mediterranean Bucket Club", "bucket_lists", 3, 30000, 5000},
        {4, "Autostrada Speed Works", "h2h", 2, 22000, 3000},
        {5, "Horizon Board Hunters", "boards", 10, 18000, 2500},
    };
  }

  // 7. 30 Bucket List challenges (all 5 objective types covered).
  static constexpr std::array<const char*, 6> kHeroCars = {
      "LAM_Huracan_14", "FER_LaFerrari_13", "MCL_P1_13", "AUD_R8V10Plus_13", "POR_918Spyder_14", "NIS_GTR_12",
  };
  for (int id = 1; id <= 30; ++id) {
    if (find_bucket_list(id)) continue;
    Fh2BucketListDef b;
    b.id = id;
    b.name = "Bucket List #" + std::to_string(id);
    b.hero_car_media = kHeroCars[static_cast<size_t>((id - 1) % 6)];
    const auto& hub = hubs[static_cast<size_t>((id - 1) % hubs.size())];
    b.start_pos = {hub.position[0] + static_cast<double>(id * 45), hub.position[1],
                   hub.position[2] - static_cast<double>(id * 20)};
    b.end_pos = {b.start_pos[0] + 850.0, b.start_pos[1], b.start_pos[2] + 350.0};
    b.trigger_radius_m = 25.0;
    b.objective = static_cast<Fh2BucketListObjective>((id - 1) % 5);
    switch (b.objective) {
      case Fh2BucketListObjective::kSpeed:
        b.target_value = 140.0 + static_cast<double>((id % 5) * 15);
        b.time_limit_s = 90.0;
        break;
      case Fh2BucketListObjective::kSkillScore:
        b.target_value = 25000.0 + static_cast<double>((id % 4) * 10000);
        b.time_limit_s = 120.0;
        break;
      case Fh2BucketListObjective::kTimeToDestination:
        b.target_value = 1.0;
        b.time_limit_s = 105.0;
        break;
      case Fh2BucketListObjective::kDrift:
        b.target_value = 15000.0 + static_cast<double>((id % 3) * 5000);
        b.time_limit_s = 110.0;
        break;
      case Fh2BucketListObjective::kNearMiss:
        b.target_value = 5.0 + static_cast<double>(id % 6);
        b.time_limit_s = 95.0;
        break;
    }
    b.reward_credits = 12000 + static_cast<int64_t>(id * 500);
    b.reward_xp = 2500 + id * 100;
    bucket_lists.push_back(std::move(b));
  }
  std::sort(bucket_lists.begin(), bucket_lists.end(),
            [](const Fh2BucketListDef& a, const Fh2BucketListDef& b) { return a.id < b.id; });

  // 8. 150 Bonus Boards (100 XP + 50 Fast Travel).
  if (bonus_boards.size() < 150) {
    for (int id = static_cast<int>(bonus_boards.size()); id < 150; ++id) {
      Fh2BonusBoardDef board;
      board.id = id;
      const bool is_ft = (id >= 100);
      board.kind = is_ft ? Fh2BonusBoardKind::kFastTravel : Fh2BonusBoardKind::kXp;
      board.key = is_ft ? ("ft_board_" + std::to_string(id - 99)) : ("xp_board_" + std::to_string(id + 1));
      board.xp_value = is_ft ? 0 : ((id % 3 == 0) ? 5000 : ((id % 2 == 0) ? 3000 : 1000));
      const double angle = static_cast<double>(id) * 0.42;
      const double radius = 250.0 + static_cast<double>(id) * 18.0;
      board.position = {std::cos(angle) * radius, 0.0, std::sin(angle) * radius};
      bonus_boards.push_back(std::move(board));
    }
  }

  // 9. 10 Barn Finds.
  static constexpr std::array<const char*, 10> kBarnCars = {
      "FER_250GTO_62",  "MAS_Tipo61_61",  "REN_AlpineA110_73", "VOL_Type2_63",   "JAG_XK120_54",
      "FER_250GT_57",   "LAM_Miura_67",   "FOR_CapriRS3100_73", "ALF_33Stradale_68", "BUG_EB110_92",
  };
  for (int i = static_cast<int>(barn_finds.size()); i < 10; ++i) {
    Fh2BarnFindDef barn;
    barn.id = i;
    barn.key = "barnfind_" + std::to_string(i + 1);
    barn.car_id = 7001 + i;
    barn.car_media = kBarnCars[static_cast<size_t>(i)];
    barn.car_name = kBarnCars[static_cast<size_t>(i)];
    const auto& hub = hubs[static_cast<size_t>(i % hubs.size())];
    barn.position = {hub.position[0] - 220.0 - i * 35.0, hub.position[1], hub.position[2] + 180.0 + i * 25.0};
    barn.rumour_center = {barn.position[0] + 45.0, barn.position[1], barn.position[2] - 35.0};
    barn.rumour_radius_m = 250.0;
    barn.trigger_radius_m = 18.0;
    barn.restore_distance_m = 6000.0 + i * 500.0;
    barn.unlock_distance_m = static_cast<double>(i) * 4000.0;
    barn_finds.push_back(std::move(barn));
  }

  // 10. Speed Traps & Zones canonical fallback when not loaded from disc XML.
  if (speed_activities.traps.empty()) {
    for (size_t i = 0; i < hubs.size(); ++i) {
      freeroam::SpeedTrapDef trap;
      trap.id = "anthem_trap_" + std::to_string(i + 1);
      trap.display_name = hubs[i].display_name + " Speed Trap";
      trap.scoreboard_id = 201 + static_cast<int>(i);
      trap.min_speed_mph = 30.0;
      const auto& p = hubs[i].position;
      trap.gate.center = {p[0] + 100.0, p[1], p[2]};
      trap.gate.left = {p[0] + 100.0 - 10.0, p[1], p[2]};
      trap.gate.right = {p[0] + 100.0 + 10.0, p[1], p[2]};
      trap.gate.width = 20.0;
      speed_activities.traps.push_back(std::move(trap));
    }
  }
  if (speed_activities.zones.empty()) {
    for (size_t i = 0; i < 3 && i < hubs.size(); ++i) {
      freeroam::SpeedZoneDef zone;
      zone.id = "anthem_zone_" + std::to_string(i + 1);
      zone.display_name = hubs[i].display_name + " Speed Zone";
      zone.scoreboard_id = 101 + static_cast<int>(i);
      zone.min_speed_mph = 30.0;
      const auto& p = hubs[i].position;
      zone.gate1.center = {p[0], p[1], p[2] + 120.0};
      zone.gate1.left = {p[0] - 10.0, p[1], p[2] + 120.0};
      zone.gate1.right = {p[0] + 10.0, p[1], p[2] + 120.0};
      zone.gate1.width = 20.0;
      zone.gate2.center = {p[0], p[1], p[2] + 520.0};
      zone.gate2.left = {p[0] - 10.0, p[1], p[2] + 520.0};
      zone.gate2.right = {p[0] + 10.0, p[1], p[2] + 520.0};
      zone.gate2.width = 20.0;
      zone.midpoint = {p[0], p[1], p[2] + 320.0};
      zone.corridor_distance_m = 400.0;
      speed_activities.zones.push_back(std::move(zone));
    }
  }
}

const Fh2DestinationHub* Fh2Catalog::find_hub_by_id(int64_t id) const {
  for (const auto& h : hubs) {
    if (h.id == id) return &h;
  }
  return nullptr;
}

const Fh2DestinationHub* Fh2Catalog::find_hub_by_key(std::string_view key) const {
  const std::string k = sanitize_key(key);
  for (const auto& h : hubs) {
    if (h.key == k) return &h;
  }
  return nullptr;
}

const Fh2CarBucketDef* Fh2Catalog::find_bucket(int64_t id) const {
  for (const auto& b : car_buckets) {
    if (b.id == id) return &b;
  }
  return nullptr;
}

const Fh2ChampionshipDef* Fh2Catalog::find_championship(int64_t id) const {
  for (const auto& c : championships) {
    if (c.id == id) return &c;
  }
  return nullptr;
}

const Fh2BucketListDef* Fh2Catalog::find_bucket_list(int id) const {
  for (const auto& b : bucket_lists) {
    if (b.id == id) return &b;
  }
  return nullptr;
}

const Fh2BarnFindDef* Fh2Catalog::find_barn_find(int id) const {
  for (const auto& b : barn_finds) {
    if (b.id == id) return &b;
  }
  return nullptr;
}

const Fh2PerkDef* Fh2Catalog::find_perk(int id) const {
  for (const auto& p : perks) {
    if (p.id == id) return &p;
  }
  return nullptr;
}

}  // namespace shift::games::fh2
