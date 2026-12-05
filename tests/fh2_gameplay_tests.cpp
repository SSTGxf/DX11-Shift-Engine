// Pillar 3A (FH2 Open-World Core Loop) comprehensive unit tests:
//   FH2-19: Anthem road network (.nav), right-hand European traffic, GPS routing, roaming Drivatars + H2H
//   FH2-22: Horizon Road Trip Director (6 Destination Hubs, convoy GPS, hub visit/unlock, Horizon Finale)
//   FH2-23: 4-Race Multi-Stage Championship (CarBuckets eligibility, 20/16/14/12/10/8/6/4 points, OWTM/.owt, payouts)
//   FH2-25: Bucket List 30 challenges (5 objective types + pass/fail/badges) & carchallenges.zip runner
//   FH2-26: 5x5 Perks Tree (adjacency + modifiers), Skill Song 2x banking, XP -> Level-up -> seeded Wheelspins,
//           Wristbands & Sponsorship Deals
//   FH2-27: 150 Bonus Boards (100 XP + 50 Fast Travel linear discount -> 0 CR), 10 Barn Finds 7-state machine,
//           Speed Traps/Zones, Road Discovery, Car Meets + Showdown/Drag + .fcx showcase playback
//   FH2-28: Isolated atomic save persistence (fh2_save.txt + garage.txt + MotorsportTuning + perk-discounted upgrades)
//           & read-only LavenderShiftProfileImporter (ForzaProfile.body + PlayerDatabase.sqlite)
//
// Also supports `--corpus` mode (exit 77 when SHIFT_FH2_ISO is unset) to validate against a local FH2 XGD3 ISO.
#include <sqlite3.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "drive/motorsport_sim.h"
#include "drive/vehicle.h"
#include "fh1data/car_recording.h"
#include "games/fh2/fh2_catalog.h"
#include "games/fh2/fh2_challenges.h"
#include "games/fh2/fh2_collectibles.h"
#include "games/fh2/fh2_module.h"
#include "games/fh2/fh2_navigation.h"
#include "games/fh2/fh2_progression.h"
#include "games/fh2/fh2_road_trip.h"
#include "games/fh2/fh2_save.h"
#include "games/fh2/fh2_session.h"
#include "games/fh2/fh2_showcases.h"
#include "profile/profile.h"
#include "shift/vfs/vfs.h"
#include "world/world_backend.h"

namespace fs = std::filesystem;
namespace fh2 = shift::games::fh2;

namespace {

int g_failures = 0;

void check(bool cond, const char* expr, int line) {
  if (!cond) {
    std::fprintf(stderr, "FAIL line %d: %s\n", line, expr);
    ++g_failures;
  }
}

#define CHECK(expr) check(static_cast<bool>(expr), #expr, __LINE__)

struct TempDir {
  fs::path path;
  explicit TempDir(const char* tag) {
    path = fs::temp_directory_path() / ("shift_fh2_test_" + std::string(tag));
    std::error_code ec;
    fs::remove_all(path, ec);
    fs::create_directories(path, ec);
  }
  ~TempDir() {
    std::error_code ec;
    fs::remove_all(path, ec);
  }
};

void push_u16_le(std::vector<uint8_t>& b, uint16_t v) {
  b.push_back(static_cast<uint8_t>(v & 0xFFu));
  b.push_back(static_cast<uint8_t>((v >> 8) & 0xFFu));
}

void push_u32_le(std::vector<uint8_t>& b, uint32_t v) {
  b.push_back(static_cast<uint8_t>(v & 0xFFu));
  b.push_back(static_cast<uint8_t>((v >> 8) & 0xFFu));
  b.push_back(static_cast<uint8_t>((v >> 16) & 0xFFu));
  b.push_back(static_cast<uint8_t>((v >> 24) & 0xFFu));
}

void push_u16_be(std::vector<uint8_t>& b, uint16_t v) {
  b.push_back(static_cast<uint8_t>((v >> 8) & 0xFFu));
  b.push_back(static_cast<uint8_t>(v & 0xFFu));
}

void push_u32_be(std::vector<uint8_t>& b, uint32_t v) {
  b.push_back(static_cast<uint8_t>((v >> 24) & 0xFFu));
  b.push_back(static_cast<uint8_t>((v >> 16) & 0xFFu));
  b.push_back(static_cast<uint8_t>((v >> 8) & 0xFFu));
  b.push_back(static_cast<uint8_t>(v & 0xFFu));
}

void push_f32_be(std::vector<uint8_t>& b, float f) {
  uint32_t u = 0;
  std::memcpy(&u, &f, 4);
  push_u32_be(b, u);
}

uint32_t zip_crc32(std::span<const uint8_t> data) {
  uint32_t crc = 0xFFFFFFFFu;
  for (uint8_t b : data) {
    crc ^= b;
    for (int i = 0; i < 8; ++i) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
  }
  return ~crc;
}

// Builds a standard uncompressed (method 0) ZIP archive from (name, bytes) pairs.
std::vector<uint8_t> make_stored_zip(const std::vector<std::pair<std::string, std::vector<uint8_t>>>& files) {
  std::vector<uint8_t> zip;
  std::vector<uint32_t> offsets;
  std::vector<uint32_t> crcs;
  offsets.reserve(files.size());
  crcs.reserve(files.size());
  for (const auto& [name, data] : files) {
    const uint32_t crc = zip_crc32(data);
    offsets.push_back(static_cast<uint32_t>(zip.size()));
    crcs.push_back(crc);
    push_u32_le(zip, 0x04034B50u);
    push_u16_le(zip, 20);
    push_u16_le(zip, 0);
    push_u16_le(zip, 0);  // stored
    push_u16_le(zip, 0);
    push_u16_le(zip, 0);
    push_u32_le(zip, crc);
    push_u32_le(zip, static_cast<uint32_t>(data.size()));
    push_u32_le(zip, static_cast<uint32_t>(data.size()));
    push_u16_le(zip, static_cast<uint16_t>(name.size()));
    push_u16_le(zip, 0);
    zip.insert(zip.end(), name.begin(), name.end());
    zip.insert(zip.end(), data.begin(), data.end());
  }
  const uint32_t cd_off = static_cast<uint32_t>(zip.size());
  for (size_t i = 0; i < files.size(); ++i) {
    const auto& [name, data] = files[i];
    push_u32_le(zip, 0x02014B50u);
    push_u16_le(zip, 20);
    push_u16_le(zip, 20);
    push_u16_le(zip, 0);
    push_u16_le(zip, 0);
    push_u16_le(zip, 0);
    push_u16_le(zip, 0);
    push_u32_le(zip, crcs[i]);
    push_u32_le(zip, static_cast<uint32_t>(data.size()));
    push_u32_le(zip, static_cast<uint32_t>(data.size()));
    push_u16_le(zip, static_cast<uint16_t>(name.size()));
    push_u16_le(zip, 0);
    push_u16_le(zip, 0);
    push_u16_le(zip, 0);
    push_u16_le(zip, 0);
    push_u32_le(zip, 0);
    push_u32_le(zip, offsets[i]);
    zip.insert(zip.end(), name.begin(), name.end());
  }
  const uint32_t cd_size = static_cast<uint32_t>(zip.size()) - cd_off;
  push_u32_le(zip, 0x06054B50u);
  push_u16_le(zip, 0);
  push_u16_le(zip, 0);
  push_u16_le(zip, static_cast<uint16_t>(files.size()));
  push_u16_le(zip, static_cast<uint16_t>(files.size()));
  push_u32_le(zip, cd_size);
  push_u32_le(zip, cd_off);
  push_u16_le(zip, 0);
  return zip;
}

std::vector<uint8_t> str_bytes(std::string_view s) { return std::vector<uint8_t>(s.begin(), s.end()); }

// Serializes a synthetic big-endian Forza .nav file (matching traffic::parse_nav).
struct SyntheticNavBuilder {
  struct Node {
    float x = 0, y = 0, z = 0;
  };
  struct Way {
    std::vector<uint32_t> nodes;
    std::vector<std::pair<std::string, std::string>> tags;
  };
  std::vector<Node> nodes;
  std::vector<Way> ways;

  uint32_t add_node(float x, float z, float y = 0.0f) {
    nodes.push_back(Node{x, y, z});
    return static_cast<uint32_t>(nodes.size() - 1);
  }

  void add_road(const std::vector<uint32_t>& ns, const std::string& type, const std::string& name,
                const std::string& density = "1") {
    ways.push_back(Way{ns, {{"road_type", type}, {"display_name", name}, {"traffic_density", density}}});
  }

  std::vector<uint8_t> build() const {
    std::vector<std::string> keys, values;
    auto intern = [](std::vector<std::string>& pool, const std::string& s) -> uint32_t {
      for (uint32_t i = 0; i < pool.size(); ++i) {
        if (pool[i] == s) return i;
      }
      pool.push_back(s);
      return static_cast<uint32_t>(pool.size() - 1);
    };

    std::vector<uint32_t> way_nodes;
    std::vector<std::pair<uint32_t, uint32_t>> tags;
    struct WayRec {
      uint32_t nc, nf, tc, tf;
    };
    std::vector<WayRec> w_recs;
    std::vector<std::vector<std::pair<uint32_t, uint32_t>>> back_per_node(nodes.size());

    for (uint32_t wi = 0; wi < ways.size(); ++wi) {
      const auto& w = ways[wi];
      WayRec r{};
      r.nf = static_cast<uint32_t>(way_nodes.size());
      r.nc = static_cast<uint32_t>(w.nodes.size());
      for (uint32_t pos = 0; pos < w.nodes.size(); ++pos) {
        way_nodes.push_back(w.nodes[pos]);
        back_per_node[w.nodes[pos]].push_back({wi, pos});
      }
      r.tf = static_cast<uint32_t>(tags.size());
      for (const auto& [k, v] : w.tags) {
        tags.push_back({intern(keys, k), intern(values, v)});
      }
      r.tc = static_cast<uint32_t>(tags.size()) - r.tf;
      w_recs.push_back(r);
    }

    std::vector<std::pair<uint32_t, uint32_t>> node_ways;
    std::vector<std::pair<uint32_t, uint32_t>> node_back_spans(nodes.size());
    for (size_t ni = 0; ni < nodes.size(); ++ni) {
      const uint32_t first = static_cast<uint32_t>(node_ways.size());
      for (const auto& p : back_per_node[ni]) node_ways.push_back(p);
      node_back_spans[ni] = {static_cast<uint32_t>(back_per_node[ni].size()), first};
    }

    std::vector<uint32_t> k_off, v_off;
    std::string k_blob, v_blob;
    for (const auto& k : keys) {
      k_off.push_back(static_cast<uint32_t>(k_blob.size()));
      k_blob += k;
      k_blob.push_back('\0');
    }
    for (const auto& v : values) {
      v_off.push_back(static_cast<uint32_t>(v_blob.size()));
      v_blob += v;
      v_blob.push_back('\0');
    }

    std::vector<uint8_t> out;
    push_u32_be(out, traffic::NavMap::kMagic);
    push_u32_be(out, static_cast<uint32_t>(nodes.size()));
    push_u32_be(out, static_cast<uint32_t>(ways.size()));
    push_u32_be(out, static_cast<uint32_t>(tags.size()));
    push_u32_be(out, static_cast<uint32_t>(way_nodes.size()));
    push_u32_be(out, static_cast<uint32_t>(node_ways.size()));
    push_u32_be(out, static_cast<uint32_t>(keys.size()));
    push_u32_be(out, static_cast<uint32_t>(values.size()));
    push_u32_be(out, static_cast<uint32_t>(k_blob.size()));
    push_u32_be(out, static_cast<uint32_t>(v_blob.size()));

    for (size_t i = 0; i < nodes.size(); ++i) {
      push_u32_be(out, static_cast<uint32_t>(i + 1));
      push_f32_be(out, nodes[i].x);
      push_f32_be(out, nodes[i].y);
      push_f32_be(out, nodes[i].z);
      push_u32_be(out, node_back_spans[i].first);
      push_u32_be(out, node_back_spans[i].second);
      push_u32_be(out, 0);
      push_u32_be(out, 0);
    }
    for (const auto& wr : w_recs) {
      push_u32_be(out, wr.nc);
      push_u32_be(out, wr.nf);
      push_u32_be(out, wr.tc);
      push_u32_be(out, wr.tf);
    }
    for (uint32_t wn : way_nodes) push_u32_be(out, wn);
    for (const auto& nw : node_ways) {
      push_u32_be(out, nw.first);
      push_u32_be(out, nw.second);
    }
    for (const auto& tg : tags) {
      push_u32_be(out, tg.first);
      push_u32_be(out, tg.second);
    }
    for (uint32_t o : k_off) push_u32_be(out, o);
    for (uint32_t o : v_off) push_u32_be(out, o);
    out.insert(out.end(), k_blob.begin(), k_blob.end());
    out.insert(out.end(), v_blob.begin(), v_blob.end());
    push_u32_be(out, traffic::NavMap::kMagic);
    return out;
  }
};

std::vector<uint8_t> make_synthetic_anthem_nav() {
  SyntheticNavBuilder b;
  // Long 4 km straight corridor north (0, 0) -> (0, 4000) + branch east to Nice (1450, -900) and west to Sisteron
  std::vector<uint32_t> main_highway;
  for (int i = 0; i <= 40; ++i) {
    main_highway.push_back(b.add_node(0.0f, static_cast<float>(i * 100)));
  }
  b.add_road(main_highway, "a", "Autoroute du Soleil", "1");

  const uint32_t e1 = b.add_node(700.0f, 0.0f);
  const uint32_t e2 = b.add_node(1450.0f, 0.0f);
  const uint32_t e3 = b.add_node(1450.0f, -900.0f);
  b.add_road({main_highway[0], e1, e2, e3}, "a", "Promenade des Anglais", "1");

  const uint32_t w1 = b.add_node(-600.0f, 800.0f);
  const uint32_t w2 = b.add_node(-1200.0f, 800.0f);
  b.add_road({main_highway[8], w1, w2}, "b", "Route de Sisteron", "1");

  return b.build();
}

std::vector<uint8_t> make_synthetic_owt(bool closed) {
  std::vector<uint8_t> b;
  b.insert(b.end(), {'O', 'W', 'T', 'M'});
  push_u32_be(b, 1u);
  push_u32_be(b, 0u);
  push_u32_be(b, 0u);
  push_u32_be(b, 4u);  // 4 points
  push_u32_be(b, closed ? 1u : 0u);
  push_u32_be(b, 0u);
  push_u32_be(b, 0u);

  const float pts[4][3] = {
      {0.0f, 0.0f, 0.0f},
      {0.0f, 0.0f, 300.0f},
      {300.0f, 0.0f, 300.0f},
      {300.0f, 0.0f, 0.0f},
  };
  for (int i = 0; i < 4; ++i) {
    push_f32_be(b, pts[i][0]);
    push_f32_be(b, pts[i][1]);
    push_f32_be(b, pts[i][2]);
    push_f32_be(b, 0.0f);
    push_f32_be(b, -6.0f);
    push_f32_be(b, 0.0f);
    push_f32_be(b, 0.0f);
    push_f32_be(b, 0.0f);
    push_f32_be(b, 0.1f);
    push_f32_be(b, 0.0f);
    push_f32_be(b, 0.0f);
    push_f32_be(b, 0.0f);
  }
  b.insert(b.end(), {'O', 'W', 'T', 'M'});
  push_u32_be(b, 1u);
  push_u32_be(b, 0u);
  push_u32_be(b, 0u);
  return b;
}

std::vector<uint8_t> make_synthetic_fcx() {
  std::vector<uint8_t> b;
  push_u32_be(b, 2u);  // version 2
  b.push_back(1u);     // header flag
  push_u32_be(b, 1u);  // track_count
  b.resize(28u, 0u);   // frames start at byte 28
  for (int i = 0; i < 4; ++i) {
    const float t = static_cast<float>(i) * 0.5f;
    const float z = static_cast<float>(i) * 15.0f;
    push_u16_be(b, 0u);
    push_u32_be(b, static_cast<uint32_t>(i * 500));  // tick_ms
    push_f32_be(b, t);                               // time_s
    push_u16_be(b, 0x4000u);                         // control_flags
    b.push_back(3u);                                 // gear_flags
    push_f32_be(b, 0.0f);                            // x
    push_f32_be(b, 0.2f);                            // y
    push_f32_be(b, z);                               // z
    push_u16_be(b, 0u);
    push_u16_be(b, 0u);
    push_u16_be(b, 0u);
    b.push_back(0u);
    b.push_back(0u);
    b.push_back(0u);
  }
  return b;
}

std::vector<uint8_t> build_sqlite_bytes(std::string_view sql) {
  sqlite3* db = nullptr;
  CHECK(sqlite3_open(":memory:", &db) == SQLITE_OK);
  char* err = nullptr;
  const int rc = sqlite3_exec(db, std::string(sql).c_str(), nullptr, nullptr, &err);
  if (rc != SQLITE_OK) {
    std::fprintf(stderr, "sqlite build error: %s\n", err ? err : "?");
    sqlite3_free(err);
    CHECK(false);
  }
  sqlite3_int64 sz = 0;
  unsigned char* raw = sqlite3_serialize(db, "main", &sz, 0);
  CHECK(raw != nullptr && sz > 0);
  std::vector<uint8_t> out(raw, raw + sz);
  sqlite3_free(raw);
  sqlite3_close(db);
  return out;
}

std::shared_ptr<shift::vfs::MemoryMount> make_synthetic_fh2_mount() {
  auto mem = std::make_shared<shift::vfs::MemoryMount>("fh2_synthetic");
  mem->add_file("media/tracks/anthem/anthem.nav", make_synthetic_anthem_nav());
  mem->add_file("media/aiopenworld/anthem/ribbon_00/route_101.owt", make_synthetic_owt(true));
  mem->add_file("media/carmeets/nice_showcase.fcx", make_synthetic_fcx());

  const std::string ai_xml =
      "<AIOpenWorld>"
      "<Settings name=\"freeroam\">"
      "<CarList numInitialTrafficCars=\"3\" numInitialFestivalCars=\"2\" maxLoadedTrafficModels=\"4\">"
      "<Car model=\"1001\"/><Car model=\"1002\"/>"
      "</CarList>"
      "<DensityList cartype=\"traffic\"><Density id=\"1\" min=\"1.0\" max=\"2.0\" speed=\"45\"/></DensityList>"
      "<DensityList cartype=\"festival\"><Density id=\"1\" min=\"0.5\" max=\"1.0\" speed=\"60\"/></DensityList>"
      "</Settings>"
      "</AIOpenWorld>";
  const std::string reg_xml =
      "<Registry>"
      "<Value id=\"AI/Spawning/MinTraffic\" type=\"float\" value=\"4\"/>"
      "<Value id=\"AI/Spawning/MaxTraffic\" type=\"float\" value=\"8\"/>"
      "</Registry>";
  mem->add_file("media/gametunablesettings.zip",
                make_stored_zip({
                    {"AIOpenWorld.xml", str_bytes(ai_xml)},
                    {"GlobalRegistry.xml", str_bytes(reg_xml)},
                }));

  const std::string db_sql = R"SQL(
    CREATE TABLE RoadTripLocations(Id INTEGER, DisplayName TEXT, PosX REAL, PosY REAL, PosZ REAL, Radius REAL);
    INSERT INTO RoadTripLocations VALUES (1, 'Nice', 1450.0, 5.0, -900.0, 140.0);
    INSERT INTO RoadTripLocations VALUES (2, 'Sisteron', -1200.0, 12.0, 800.0, 140.0);
    CREATE TABLE RoadTrips(Id INTEGER, Name TEXT, DestinationLocationId INTEGER, OrderIndex INTEGER, EventSetId INTEGER);
    INSERT INTO RoadTrips VALUES (1, 'Riviera Cruise', 1, 0, 1);
    INSERT INTO RoadTrips VALUES (2, 'Sisteron Alpine Run', 2, 1, 2);
    CREATE TABLE DestinationEventSets(Id INTEGER, Name TEXT);
    INSERT INTO DestinationEventSets VALUES (1, 'Nice Events');
    CREATE TABLE DestinationEvents(Id INTEGER, EventSetId INTEGER, Name TEXT);
    INSERT INTO DestinationEvents VALUES (1, 1, 'Nice Coastal Championship');
    CREATE TABLE CarBuckets(Id INTEGER, Name TEXT, MinPI INTEGER, MaxPI INTEGER);
    INSERT INTO CarBuckets VALUES (1, 'Modern Supercars', 700, 999);
    INSERT INTO CarBuckets VALUES (2, 'Anything Goes', 100, 999);
    CREATE TABLE MultiStageSeriesEvents(Id INTEGER, Name TEXT, DestinationLocationId INTEGER, CarBucketId INTEGER, IsFinale INTEGER, CashPrize INTEGER, XpPrize INTEGER);
    INSERT INTO MultiStageSeriesEvents VALUES (1, 'Nice Riviera Series', 1, 1, 0, 50000, 9000);
    INSERT INTO MultiStageSeriesEvents VALUES (2, 'Sisteron Alpine Series', 2, 2, 0, 50000, 9000);
    CREATE TABLE MultiStageSeriesRaces(Id INTEGER, MultiStageSeriesEventId INTEGER, StageIndex INTEGER, Name TEXT, RaceType TEXT, Laps INTEGER, RouteId INTEGER, CashPrize INTEGER, XpPrize INTEGER);
    INSERT INTO MultiStageSeriesRaces VALUES (101, 1, 0, 'Nice Harbor Circuit', 'Circuit', 3, 101, 16000, 2600);
    INSERT INTO MultiStageSeriesRaces VALUES (102, 1, 1, 'Corniche Sprint', 'Sprint', 1, 102, 16000, 2600);
    INSERT INTO MultiStageSeriesRaces VALUES (103, 1, 2, 'Vineyard Cross Country', 'CrossCountry', 1, 103, 16000, 2600);
    INSERT INTO MultiStageSeriesRaces VALUES (104, 1, 3, 'Nice Midnight Street', 'Street', 1, 104, 16000, 2600);
    CREATE TABLE Perks(Id INTEGER, Row INTEGER, Col INTEGER, Name TEXT, Description TEXT, Cost INTEGER);
    CREATE TABLE NewProfile_PerkUnlock(PerkId INTEGER);
    INSERT INTO NewProfile_PerkUnlock VALUES (12);
    CREATE TABLE Wristbands(Id INTEGER, Name TEXT, MinLevel INTEGER, MinXp INTEGER, MinChampionships INTEGER);
    INSERT INTO Wristbands VALUES (0, 'Yellow Wristband', 1, 0, 0);
    INSERT INTO Wristbands VALUES (1, 'Green Wristband', 3, 30000, 1);
    INSERT INTO Wristbands VALUES (2, 'Blue Wristband', 6, 75000, 2);
    CREATE TABLE SponsorshipDeals(Id INTEGER, Name TEXT, ObjectiveType TEXT, TargetCount INTEGER, RewardCredits INTEGER, RewardXp INTEGER);
    INSERT INTO SponsorshipDeals VALUES (1, 'Riviera Touring', 'championships', 1, 25000, 4000);
    INSERT INTO SponsorshipDeals VALUES (2, 'Skill Masters', 'skills', 1, 15000, 2000);
    CREATE TABLE BarnfindCars(Id INTEGER, CarId INTEGER, MediaName TEXT, RestoreDistance REAL);
    INSERT INTO BarnfindCars VALUES (0, 7001, 'FER_250GTO_62', 2000.0);
    CREATE TABLE CarChallenges(Id INTEGER, CarId INTEGER);
    INSERT INTO CarChallenges VALUES (1, 2001);
  )SQL";
  mem->add_file("media/db/gamedb.slt", build_sqlite_bytes(db_sql));

  const std::string dest_xml =
      "<Destinations>"
      "<Destination id=\"3\" name=\"Montellino\" x=\"2100\" y=\"18\" z=\"1100\" radius=\"140\"/>"
      "</Destinations>";
  const std::string bucket_xml =
      "<BucketLists>"
      "<Bucket id=\"1\" name=\"Huracan Coastal Blast\" car=\"LAM_Huracan_14\" startx=\"100\" starty=\"0\" startz=\"100\" endx=\"900\" endy=\"0\" endz=\"100\" radius=\"30\" objective=\"speed\" target=\"150\" timelimit=\"60\"/>"
      "</BucketLists>";
  const std::string barn_xml =
      "<BarnFinds>"
      "<BarnFind name=\"barnfind_1\" carid=\"7001\" carmedia=\"FER_250GTO_62\" x=\"500\" y=\"0\" z=\"500\" radius=\"25\" hintradius=\"200\" restoredistance=\"2000\"/>"
      "</BarnFinds>";
  const std::string trap_xml =
      "<SpeedCameras>"
      "<SpeedCamera id=\"nice_trap_01\" displayname=\"Promenade Trap\" scoreboardid=\"201\" x=\"0\" y=\"0\" z=\"500\" minspeed=\"30\"/>"
      "</SpeedCameras>";
  const std::string zone_xml =
      "<AverageSpeeds>"
      "<AverageSpeed id=\"nice_zone_01\" displayname=\"Coast Zone\" scoreboardid=\"101\" x1=\"0\" z1=\"1000\" x2=\"0\" z2=\"1400\" minspeed=\"30\"/>"
      "</AverageSpeeds>";
  mem->add_file("media/gamemodes.zip",
                make_stored_zip({
                    {"Anthem/Anthem_DestinationAreas.xml", str_bytes(dest_xml)},
                    {"Anthem/Anthem_DestinationHUB.xml", str_bytes(dest_xml)},
                    {"Anthem/Bucket_Challenges_StartEnd_Locations.xml", str_bytes(bucket_xml)},
                    {"Anthem/bucketlist_activations.xml", str_bytes(bucket_xml)},
                    {"Anthem/barnfinds.xml", str_bytes(barn_xml)},
                    {"Anthem/speed_camera.xml", str_bytes(trap_xml)},
                    {"Anthem/average_speed.xml", str_bytes(zone_xml)},
                }));

  const std::string cc_xml = R"XML(
    <car_challenges>
      <display title="IDS_CC_SpeedTest" description="IDS_CC_SpeedDesc"/>
      <pass_when>
        <speed is="more_than" value="100"/>
      </pass_when>
    </car_challenges>
  )XML";
  mem->add_file("media/carchallenges.zip", make_stored_zip({{"carchallenges_2001.xml", str_bytes(cc_xml)}}));
  return mem;
}

void test_fh2_19_navigation_traffic_drivatars() {
  shift::vfs::VirtualFileSystem vfs;
  vfs.mount(make_synthetic_fh2_mount(), shift::vfs::MountLayer::kBaseDisc);

  fh2::Fh2NavigationSystem nav;
  std::string err;
  CHECK(nav.load_from_vfs(vfs, 2014, &err));
  CHECK(nav.ready());
  CHECK(nav.loaded_tunables_from_vfs());
  CHECK(std::fabs(nav.lane_offset_m() - 2.2) < 1e-6);
  CHECK(nav.roads().roads().size() == 3u);

  // GPS route from origin to Nice hub along synthetic Anthem nav graph.
  const auto prompt = nav.set_gps_destination(1450.0, -900.0, traffic::GpsDestKind::kFestival, "Nice", 0.0, 200.0);
  CHECK(prompt.kind == traffic::GpsPromptEvent::Kind::kDestinationSet);
  CHECK(nav.gps_navigator().active());
  CHECK(nav.gps_navigator().route().valid);
  CHECK(nav.gps_navigator().route().total_length > 2000.0);

  // Step population and verify right-hand European lanes (positive lateral offset).
  for (int i = 0; i < 30; ++i) {
    const double t = static_cast<double>(i) * 0.25;
    (void)nav.step(0.25, t, {0.0, 0.0, 200.0 + t * 15.0}, {0.0, 0.0, 15.0}, 0.0, 15.0, 750);
  }
  CHECK(nav.traffic_population() != nullptr);
  CHECK(!nav.traffic_population()->cars().empty());
  for (const auto& c : nav.traffic_population()->cars()) {
    if (c.lane_index == 0) CHECK(c.target_lateral > 0.0);
  }

  // Spawn roaming Drivatar ahead & run an instant Head-to-Head challenge to completion.
  const traffic::P3 start_pos{0.0, 0.0, 100.0};
  const uint32_t opp_id = nav.spawn_drivatar_ahead(start_pos, 0.0, 18.0);
  CHECK(opp_id != 0u);
  CHECK(nav.start_head_to_head(start_pos, 0.0, 10.0, opp_id));
  CHECK(nav.drivatars()->h2h_active());

  const auto finish = nav.drivatars()->h2h_finish_pos();
  bool finished = false;
  freeroam::HeadToHeadResult result{};
  // Drive smoothly along the corridor to the finish gate so player wins cleanly.
  for (int i = 1; i <= 40; ++i) {
    const double frac = static_cast<double>(i) / 40.0;
    const traffic::P3 p{start_pos.x + (finish[0] - start_pos.x) * frac, 0.0,
                        start_pos.z + (finish[2] - start_pos.z) * frac};
    const auto st = nav.step(0.25, 10.0 + i * 0.25, p, {0.0, 0.0, 85.0}, 0.0, 85.0, 750);
    if (st.h2h_finished) {
      finished = true;
      result = st.h2h_result;
      break;
    }
  }
  CHECK(finished);
  CHECK(result.won);
  CHECK(result.payout_credits > 0);
  CHECK(result.driver_xp > 0);
}

void test_fh2_22_23_road_trips_and_championships() {
  shift::vfs::VirtualFileSystem vfs;
  vfs.mount(make_synthetic_fh2_mount(), shift::vfs::MountLayer::kBaseDisc);

  fh2::Fh2Catalog cat;
  std::string err;
  CHECK(cat.load_from_vfs(vfs, &err));
  CHECK(cat.stats.used_db);
  CHECK(cat.stats.used_gamemodes_zip);
  CHECK(cat.stats.used_carchallenges_zip);
  CHECK(cat.stats.db_tables_found >= 10u);
  CHECK(cat.hubs.size() == 6u);
  CHECK(cat.find_hub_by_key("nice") != nullptr);
  CHECK(cat.find_hub_by_key("sisteron") != nullptr);
  CHECK(cat.find_hub_by_key("montellino") != nullptr);
  CHECK(cat.find_hub_by_key("castelletto") != nullptr);
  CHECK(cat.find_hub_by_key("san_giovanni") != nullptr);
  CHECK(cat.find_hub_by_key("saint_martin") != nullptr);

  // Road Trip Director: start convoy to Sisteron (hub 1) and arrive.
  fh2::Fh2NavigationSystem nav;
  CHECK(nav.load_from_vfs(vfs, 2014, &err));
  fh2::Fh2RoadTripDirector director;
  director.init(cat.hubs, 2);
  CHECK(director.visited_hub_count() == 1);  // Nice central starts visited
  CHECK(director.start_road_trip(1, {0.0, 0.0, 200.0}, &nav));
  CHECK(director.state().active);
  CHECK(nav.gps_navigator().active());
  CHECK(!director.update_convoy({-400.0, 0.0, 600.0}, &nav));
  CHECK(director.update_convoy({-1200.0, 12.0, 800.0}, &nav));
  CHECK(!director.state().active);
  CHECK(director.state().convoy_arrived);
  CHECK(director.visited_hub_count() == 2);

  // CarBuckets eligibility check.
  const auto* supercars = cat.find_bucket(1);
  CHECK(supercars != nullptr);
  fh2::Fh2CarEligibilityInput low_car{};
  low_car.pi = 500;
  std::string reason;
  CHECK(!fh2::check_car_bucket_eligibility(*supercars, low_car, &reason));
  fh2::Fh2CarEligibilityInput huracan{};
  huracan.props.year = 2014;
  huracan.pi = 865;
  CHECK(fh2::check_car_bucket_eligibility(*supercars, huracan, &reason));

  // Points table verification: 20/16/14/12/10/8/6/4.
  const int expected_pts[8] = {20, 16, 14, 12, 10, 8, 6, 4};
  for (int place = 1; place <= 8; ++place) {
    CHECK(fh2::championship_points_for_place(place) == expected_pts[place - 1]);
  }

  // 4-Race Multi-Stage Championship with OWTM .owt on stage 0 + 4 race types.
  const auto* nice_champ = cat.find_championship(1);
  CHECK(nice_champ != nullptr);
  CHECK(nice_champ->stages.size() == 4u);
  fh2::Fh2ChampionshipSession champ;
  CHECK(champ.start(*nice_champ, supercars, huracan, &vfs, &err));
  CHECK(champ.has_owt_route());
  CHECK(champ.active_owt().points.size() == 4u);
  CHECK(champ.active_route_length_m() > 1000.0);
  CHECK(champ.current_race_type() == fh2::Fh2RaceType::kCircuit);

  const auto p0 = champ.complete_current_stage(1, {}, 1.0, 1.0, &vfs);
  CHECK(p0.points_awarded == 20 && p0.credits > 0 && p0.xp > 0);
  CHECK(champ.current_race_type() == fh2::Fh2RaceType::kSprint);
  const auto p1 = champ.complete_current_stage(2, {}, 1.0, 1.0, &vfs);
  CHECK(p1.points_awarded == 16);
  CHECK(champ.current_race_type() == fh2::Fh2RaceType::kCrossCountry);
  const auto p2 = champ.complete_current_stage(1, {}, 1.0, 1.0, &vfs);
  CHECK(p2.points_awarded == 20);
  CHECK(champ.current_race_type() == fh2::Fh2RaceType::kStreet);
  const auto p3 = champ.complete_current_stage(1, {}, 1.0, 1.0, &vfs);
  CHECK(p3.points_awarded == 20);
  CHECK(champ.is_complete());

  const auto outcome1 = champ.finalize(1.0, 1.0);
  CHECK(outcome1.finished && outcome1.won && outcome1.podium);
  CHECK(outcome1.player_points == 76);
  CHECK(outcome1.bonus_credits == nice_champ->championship_bonus_credits);
  director.record_championship_result(outcome1);
  CHECK(!director.state().finale_unlocked);

  // Complete second championship to unlock Horizon Finale (threshold = 2).
  const auto* sisteron_champ = cat.find_championship(2);
  CHECK(sisteron_champ != nullptr);
  CHECK(champ.start(*sisteron_champ, cat.find_bucket(2), huracan, &vfs, &err));
  for (size_t s = 0; s < sisteron_champ->stages.size(); ++s) {
    (void)champ.complete_current_stage(1);
  }
  director.record_championship_result(champ.finalize());
  CHECK(director.state().finale_unlocked);

  // Win Horizon Finale!
  const auto* finale = cat.find_championship(999);
  CHECK(finale != nullptr && finale->is_finale);
  CHECK(champ.start(*finale, nullptr, huracan, &vfs, &err));
  (void)champ.complete_current_stage(1);
  const auto finale_out = champ.finalize();
  CHECK(finale_out.won && finale_out.is_finale);
  director.record_championship_result(finale_out);
  CHECK(director.state().finale_won);
}

void test_fh2_25_bucket_lists_and_car_challenges() {
  shift::vfs::VirtualFileSystem vfs;
  vfs.mount(make_synthetic_fh2_mount(), shift::vfs::MountLayer::kBaseDisc);
  fh2::Fh2Catalog cat;
  CHECK(cat.load_from_vfs(vfs));
  CHECK(cat.bucket_lists.size() == 30u);

  fh2::Fh2BucketListSession bl;
  bl.init(cat.bucket_lists);
  CHECK(bl.find_nearby_trigger({105.0, 0.0, 100.0}) == 1);

  // Test all 5 objective types (ids 1..5 cover Speed, SkillScore, TimeToDestination, Drift, NearMiss).
  // 1. Speed (id 1)
  CHECK(bl.start(1));
  fh2::Fh2BucketListOutcome out{};
  CHECK(bl.step({1.0, {100.0, 0.0, 100.0}, 160.0, 0.0, 0.0, 0}, &out) == fh2::Fh2BucketListStatus::kPassed);
  CHECK(out.passed && out.newly_completed && bl.is_completed(1));

  // 2. SkillScore (id 2)
  const auto* bl2 = cat.find_bucket_list(2);
  CHECK(bl2 != nullptr && bl2->objective == fh2::Fh2BucketListObjective::kSkillScore);
  CHECK(bl.start(2));
  CHECK(bl.step({2.0, bl2->start_pos, 80.0, bl2->target_value + 100.0, 0.0, 0}, &out) ==
        fh2::Fh2BucketListStatus::kPassed);

  // 3. TimeToDestination (id 3)
  const auto* bl3 = cat.find_bucket_list(3);
  CHECK(bl3 != nullptr && bl3->objective == fh2::Fh2BucketListObjective::kTimeToDestination);
  CHECK(bl.start(3));
  CHECK(bl.step({10.0, bl3->end_pos, 100.0, 0.0, 0.0, 0}, &out) == fh2::Fh2BucketListStatus::kPassed);

  // 4. Drift (id 4)
  const auto* bl4 = cat.find_bucket_list(4);
  CHECK(bl4 != nullptr && bl4->objective == fh2::Fh2BucketListObjective::kDrift);
  CHECK(bl.start(4));
  CHECK(bl.step({5.0, bl4->start_pos, 60.0, 0.0, bl4->target_value + 50.0, 0}, &out) ==
        fh2::Fh2BucketListStatus::kPassed);

  // 5. NearMiss (id 5)
  const auto* bl5 = cat.find_bucket_list(5);
  CHECK(bl5 != nullptr && bl5->objective == fh2::Fh2BucketListObjective::kNearMiss);
  CHECK(bl.start(5));
  CHECK(bl.step({5.0, bl5->start_pos, 90.0, 0.0, 0.0, static_cast<int>(bl5->target_value) + 1}, &out) ==
        fh2::Fh2BucketListStatus::kPassed);
  CHECK(bl.completed_count() == 5u);

  // Fail on timeout (id 6)
  CHECK(bl.start(6));
  CHECK(bl.step({500.0, {0.0, 0.0, 0.0}, 10.0, 0.0, 0.0, 0}, &out) == fh2::Fh2BucketListStatus::kFailed);
  CHECK(!out.passed && !bl.is_completed(6));

  // CarChallengeRunner over carchallenges.zip XML
  fh2::Fh2CarChallengeRunner runner;
  runner.init(cat.car_challenges, cat.named_locations);
  CHECK(runner.total_cars() >= 1u);
  CHECK(runner.select_car(2001));
  freeroam::club::Signal sig{};
  sig.time = 1.0;
  sig.speed_mph = 50.0;
  CHECK(runner.step(sig).empty());
  sig.time = 2.0;
  sig.speed_mph = 125.0;
  const auto passed = runner.step(sig);
  CHECK(passed.size() == 1u);
  CHECK(runner.completed_for_car(2001) == 1u);
  CHECK(runner.total_completed() == 1u);
}

void test_fh2_26_perks_skills_wheelspin_progression() {
  const fh2::Fh2Catalog cat = fh2::Fh2Catalog::make_canonical_fallback();
  CHECK(cat.perks.size() == 25u);

  fh2::Fh2ProgressionSystem prog;
  prog.init(cat, 0x123456789ABCDEF0ULL);

  // Center perk (12) starts unlocked; non-adjacent corner (0) cannot be unlocked directly.
  CHECK(prog.perks().is_unlocked(12));
  prog.set_skill_points(50);
  CHECK(!prog.unlock_perk(0));  // non-adjacent!
  CHECK(!prog.perks().fast_travel_anywhere());

  // Walk orthogonally from center (2,2)=12 -> (1,2)=7 (Car Meet) -> (0,2)=2 (Skill Multiplier Cap)
  // -> (0,1)=1 (Fast Travel Anywhere), plus (1,3)=8 (Upgrade Discount) -> (0,3)=3 (Credits) -> (0,4)=4 (Autoshow)
  // and (1,2)=7 -> (1,1)=6 -> (1,0)=5 (XP Bonus).
  CHECK(prog.unlock_perk(7));
  CHECK(prog.perks().car_meet_perk_active());
  CHECK(prog.unlock_perk(2));
  CHECK(prog.perks().skill_chain_multiplier_bonus() >= 1.0);
  CHECK(prog.unlock_perk(1));
  CHECK(prog.perks().fast_travel_anywhere());
  CHECK(prog.unlock_perk(8));
  CHECK(prog.perks().upgrade_discount_pct() >= 10);
  CHECK(prog.unlock_perk(3));
  CHECK(prog.perks().credits_multiplier() > 1.05);
  CHECK(prog.unlock_perk(4));
  CHECK(prog.perks().autoshow_discount_pct() >= 10);
  CHECK(prog.unlock_perk(6));
  CHECK(prog.unlock_perk(5));
  CHECK(prog.perks().xp_multiplier() > 1.04);

  // Skill Chain banking: Skill Song 2x multiplier doubles banked points.
  const auto normal_bank = prog.bank_skill_chain(10000, 6.0, false);
  const auto song_bank = prog.bank_skill_chain(10000, 6.0, true);
  CHECK(normal_bank.banked_points == 60000);
  CHECK(song_bank.banked_points == 120000);
  CHECK(song_bank.applied_multiplier == normal_bank.applied_multiplier * 2.0);
  CHECK(song_bank.skill_points_earned >= 4);

  // Driver XP -> Level-up -> Wheelspins -> Deterministic Seeded Reel (credits & cars).
  const auto xp_res = prog.add_xp(150000, false);
  CHECK(xp_res.levels_gained >= 10);
  CHECK(prog.pending_wheelspins() >= 10);
  CHECK(prog.wristband_tier() >= 1);

  fh2::Fh2ProgressionSystem prog_a, prog_b;
  prog_a.init(cat, 0xCAFEBABE12345678ULL);
  prog_b.init(cat, 0xCAFEBABE12345678ULL);
  prog_a.set_pending_wheelspins(20);
  prog_b.set_pending_wheelspins(20);
  bool saw_credits = false, saw_car = false;
  for (int i = 0; i < 20; ++i) {
    fh2::Fh2WheelspinPrize pa{}, pb{};
    CHECK(prog_a.spin_wheelspin(pa));
    CHECK(prog_b.spin_wheelspin(pb));
    CHECK(pa.kind == pb.kind && pa.credits == pb.credits && pa.car_id == pb.car_id && pa.label == pb.label);
    if (pa.kind == fh2::Fh2WheelspinPrize::Kind::kCredits) saw_credits = true;
    if (pa.kind == fh2::Fh2WheelspinPrize::Kind::kCar) saw_car = true;
  }
  CHECK(saw_credits && saw_car);

  // Sponsorship Deal completion & payout.
  const int64_t cr_before = prog.credits();
  const auto spon = prog.record_sponsor_action("championships", 1);
  CHECK(spon.size() == 1u);
  CHECK(prog.credits() > cr_before);
}

void test_fh2_27_collectibles_and_car_meets() {
  shift::vfs::VirtualFileSystem vfs;
  vfs.mount(make_synthetic_fh2_mount(), shift::vfs::MountLayer::kBaseDisc);
  fh2::Fh2Catalog cat;
  CHECK(cat.load_from_vfs(vfs));

  fh2::Fh2NavigationSystem nav;
  CHECK(nav.load_from_vfs(vfs));

  fh2::Fh2CollectiblesSystem col;
  col.init(cat, &nav.nav());

  // 150 Bonus Boards (100 XP + 50 Fast Travel).
  CHECK(col.total_boards() == 150);
  CHECK(col.xp_boards_total() == 100);
  CHECK(col.fast_travel_boards_total() == 50);
  CHECK(col.fast_travel_cost(10000) == 10000);

  int xp_got = 0;
  CHECK(col.smash_board(0, &xp_got));
  CHECK(xp_got >= 1000);
  CHECK(!col.smash_board(0, &xp_got));  // idempotent

  // Smash 25 Fast Travel boards (ids 100..124) -> 50% discount -> 5000 CR.
  for (int id = 100; id < 125; ++id) CHECK(col.smash_board(id, &xp_got));
  CHECK(col.fast_travel_cost(10000) == 5000);
  // Smash remaining 25 Fast Travel boards (ids 125..149) -> 100% discount -> 0 CR.
  for (int id = 125; id < 150; ++id) CHECK(col.smash_board(id, &xp_got));
  CHECK(col.fast_travel_cost(10000) == 0);

  // 10 Barn Finds full 7-state machine: NotSpawned -> Pending -> Rumour -> Found -> Restoring -> Ready -> Collected.
  CHECK(col.total_barns() == 10);
  CHECK(col.barn_state(0) == fh2::Fh2BarnState::kNotSpawned);
  CHECK(col.trigger_barn_pending(0));
  CHECK(col.barn_state(0) == fh2::Fh2BarnState::kPending);
  CHECK(col.trigger_barn_rumour(0));
  CHECK(col.barn_state(0) == fh2::Fh2BarnState::kRumour);
  CHECK(col.discover_barn(0));
  CHECK(col.barn_state(0) == fh2::Fh2BarnState::kFound);
  CHECK(col.begin_barn_restoration(0));
  CHECK(col.barn_state(0) == fh2::Fh2BarnState::kRestoring);
  CHECK(!col.advance_barn_restoration(0, 500.0));
  CHECK(col.barn_state(0) == fh2::Fh2BarnState::kRestoring);
  CHECK(col.advance_barn_restoration(0, 5000.0));
  CHECK(col.barn_state(0) == fh2::Fh2BarnState::kReady);
  garage::Garage g;
  int64_t barn_gid = 0;
  CHECK(col.collect_barn(0, &g, &barn_gid));
  CHECK(col.barn_state(0) == fh2::Fh2BarnState::kCollected);
  CHECK(barn_gid > 0 && g.cars.size() == 1u && g.cars.front().is_prize);

  // Speed Trap + Road Discovery via step().
  const auto st1 = col.step(0.5, 1.0, 0.0, 480.0, {0.0, 0.0, 520.0}, 50.0, 40.0);
  CHECK(!st1.speed_events.empty());
  CHECK(col.speed_tracker()->traps_completed() >= 1u);
  CHECK(col.road_discovery().ready());
  CHECK(col.road_discovery().visited_node_count() > 0u);

  // Car Meets: enter hub meet, AI build browser, .fcx showcase pose playback, Showdown drag race.
  fh2::Fh2CarMeetManager meets;
  meets.init(cat.hubs, &vfs);
  CHECK(meets.enter_car_meet("nice", &vfs));
  CHECK(meets.in_car_meet());
  CHECK(meets.showcase_builds().size() >= 4u);
  CHECK(meets.showcase_builds()[0].has_recording);
  const auto pose = meets.sample_showcase_pose(0, 0.75f);
  CHECK(pose.valid);
  CHECK(pose.position[2] > 20.0f && pose.position[2] < 25.0f);

  CHECK(meets.start_showdown(0, 804.67));
  const auto sd = meets.complete_showdown(10.5, 1.1, 1.1, true);
  CHECK(sd.finished && sd.player_won && sd.reward_credits > 15000);
}

void test_fh2_28_save_persistence_and_lavender_importer() {
  TempDir tmp("save_import");
  shift::vfs::VirtualFileSystem vfs;
  vfs.mount(make_synthetic_fh2_mount(), shift::vfs::MountLayer::kBaseDisc);

  // 1. OpenWorldSession facade: init -> step(drive::Vehicle) -> actions -> save -> reload.
  {
    fh2::Fh2OpenWorldSession session;
    std::string err;
    CHECK(session.init(vfs, tmp.path, &err));
    CHECK(session.initialized());

    // Step with a real drive::Vehicle.
    drive::CarParams params{};
    drive::Vehicle veh(params);
    veh.reset({0.0, 0.5, 200.0}, 0.0);
    session.step(0.05, veh, true);

    // Trigger modes & progression.
    CHECK(session.start_road_trip(1));
    CHECK(session.start_bucket_list(1));
    session.step(1.0, fh2::Fh2VehicleInput{{100.0, 0.0, 100.0}, {0.0, 0.0, 72.0}, 0.0, 72.0, 4, false, false, false,
                                           false, 850, 0.0, 0.0, 0},
                 true);
    CHECK(session.bucket_list().is_completed(1));

    session.progression().set_skill_points(10);
    CHECK(session.progression().unlock_perk(7));
    CHECK(session.progression().unlock_perk(8));  // 10% upgrade discount

    // Perk-discounted upgrade helper.
    int64_t cr = 50000;
    cars::PartRow part{};
    part.id = 9001;
    part.part_enum = 4;
    part.price = 10000;
    const auto fit = fh2::fh2_fit_upgrade_with_perks(session.garage(), session.garage().selected, part, "Brakes",
                                                     session.progression().perks(), cr);
    CHECK(fit.ok && fit.charged == 9000 && cr == 41000);

    // Save custom MotorsportTuning setup & smash a board.
    drive::MotorsportTuning tune{};
    tune.final_drive = 4.15;
    tune.tyre_psi_front = 28.5;
    session.car_tunes()[session.garage().selected] = tune;
    int xp_out = 0;
    CHECK(session.collectibles().smash_board(100, &xp_out));

    const auto hud = session.hud_summary();
    CHECK(hud.bucket_lists_completed == 1);
    CHECK(hud.bonus_boards_smashed == 1);
    CHECK(hud.fast_travel_cost_cr < 10000);
    CHECK(hud.perks_unlocked >= 3);

    CHECK(session.save(&err));
    const auto paths = fh2::resolve_fh2_save_paths(tmp.path);
    CHECK(fs::is_regular_file(paths.default_save_dir / "fh2_save.txt"));
    CHECK(fs::is_regular_file(paths.default_save_dir / "garage.txt"));
  }

  // Reload into a brand-new session and verify isolated FH2 persistence round-trip.
  {
    fh2::Fh2OpenWorldSession reloaded;
    std::string err;
    CHECK(reloaded.init(vfs, tmp.path, &err));
    CHECK(reloaded.bucket_list().is_completed(1));
    CHECK(reloaded.collectibles().is_board_smashed(100));
    CHECK(reloaded.progression().perks().is_unlocked(7));
    CHECK(reloaded.progression().perks().is_unlocked(8));
    CHECK(reloaded.progression().perks().upgrade_discount_pct() >= 10);
    CHECK(!reloaded.garage().cars.empty());
    CHECK(reloaded.car_tunes().count(reloaded.garage().selected) == 1u);
    CHECK(std::fabs(reloaded.car_tunes().at(reloaded.garage().selected).final_drive - 4.15) < 1e-4);
  }

  // 2. LavenderShiftProfileImporter (read-only import of ForzaProfile.body + PlayerDatabase.sqlite).
  const fs::path export_dir = tmp.path / "lavender_export";
  fs::create_directories(export_dir);
  {
    profile::Body body;
    profile::set_field_int(body.fields, "Main/Credits", 425000, profile::Value::kI32);
    profile::set_field_int(body.fields, "Main/XP", 92000, profile::Value::kI32);
    profile::set_field_int(body.fields, "Main/Level", 14, profile::Value::kI32);
    profile::set_field_int(body.fields, "Main/Wristband", 3, profile::Value::kI32);
    profile::set_field_int(body.fields, "Main/SkillPoints", 9, profile::Value::kI32);
    profile::set_field_int(body.fields, "Main/PerksMask", (1 << 12) | (1 << 7), profile::Value::kU32);
    const auto bytes = profile::serialize_body(body);
    std::ofstream bf(export_dir / "ForzaProfile.body", std::ios::binary | std::ios::trunc);
    bf.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
  }
  {
    sqlite3* db = nullptr;
    CHECK(sqlite3_open((export_dir / "PlayerDatabase.sqlite").string().c_str(), &db) == SQLITE_OK);
    const char* sql = R"SQL(
      CREATE TABLE Career_Garage(Id INTEGER, CarId INTEGER, PerformanceIndex REAL, ClassId INTEGER, ColorIndex INTEGER, IsPrize INTEGER);
      INSERT INTO Career_Garage VALUES (1, 2001, 0.865, 5, 2, 0);
      INSERT INTO Career_Garage VALUES (2, 7001, 0.720, 4, 0, 1);
      CREATE TABLE Career_Perks(PerkId INTEGER, Unlocked INTEGER);
      INSERT INTO Career_Perks VALUES (8, 1);
      CREATE TABLE Career_BonusBoards(BoardId INTEGER, Smashed INTEGER);
      INSERT INTO Career_BonusBoards VALUES (0, 1);
      INSERT INTO Career_BonusBoards VALUES (100, 1);
      CREATE TABLE Career_BarnFinds(BarnId INTEGER, State INTEGER, RestoreProgress REAL);
      INSERT INTO Career_BarnFinds VALUES (0, 6, 8000.0);
      CREATE TABLE Career_Championships(ChampionshipId INTEGER, Completed INTEGER, BestPlace INTEGER);
      INSERT INTO Career_Championships VALUES (1, 1, 1);
    )SQL";
    CHECK(sqlite3_exec(db, sql, nullptr, nullptr, nullptr) == SQLITE_OK);
    sqlite3_close(db);
  }

  fh2::LavenderShiftProfileImporter importer;
  CHECK(importer.importer_id() == "lavender_shift_fh2");
  CHECK(importer.source_game_id() == "fh2");
  CHECK(importer.can_import(export_dir));

  const auto generic_res = importer.import_read_only(export_dir);
  CHECK(generic_res.ok);
  CHECK(generic_res.save.credits == 425000);
  CHECK(generic_res.save.driver_xp == 92000);
  CHECK(generic_res.save.level == 14);
  CHECK(generic_res.garage.cars.size() == 2u);

  fh2::Fh2SaveState imported_fh2{};
  std::vector<std::string> notes;
  std::string imp_err;
  CHECK(importer.import_to_fh2_state(export_dir, imported_fh2, &notes, &imp_err));
  CHECK(imported_fh2.credits == 425000);
  CHECK(imported_fh2.driver_xp == 92000);
  CHECK(imported_fh2.driver_level == 14);
  CHECK(imported_fh2.wristband_tier == 3);
  CHECK((imported_fh2.perks_mask & (1u << 8)) != 0u);
  CHECK(imported_fh2.bonus_boards_smashed[0] == 1u && imported_fh2.bonus_boards_smashed[100] == 1u);
  CHECK(imported_fh2.barns.size() == 1u && imported_fh2.barns[0].state == fh2::Fh2BarnState::kCollected);
  CHECK(imported_fh2.completed_championships.count(1) == 1u && imported_fh2.won_championships.count(1) == 1u);
}

// Builds a minimal valid read-only Xbox 360 STFS (LIVE) container holding `media.zip`.
std::vector<uint8_t> make_synthetic_tu_stfs(const std::vector<uint8_t>& media_zip_bytes) {
  const uint32_t data_blocks = static_cast<uint32_t>((media_zip_bytes.size() + 0xFFFu) / 0x1000u);
  const uint32_t total_blocks = 1u + std::max<uint32_t>(1u, data_blocks);  // block 0 = file table, blocks 1..N = data
  // Read-only STFS backing block index for small (<170 blocks) container: backing = data_block + 1.
  const size_t total_size = 0xA000u + static_cast<size_t>(total_blocks + 1u) * 0x1000u;
  std::vector<uint8_t> buf(total_size, 0u);

  auto wr_u16_le = [&](size_t off, uint16_t v) {
    buf[off] = static_cast<uint8_t>(v & 0xFFu);
    buf[off + 1] = static_cast<uint8_t>((v >> 8) & 0xFFu);
  };
  auto wr_u24_le = [&](size_t off, uint32_t v) {
    buf[off] = static_cast<uint8_t>(v & 0xFFu);
    buf[off + 1] = static_cast<uint8_t>((v >> 8) & 0xFFu);
    buf[off + 2] = static_cast<uint8_t>((v >> 16) & 0xFFu);
  };
  auto wr_u32_be = [&](size_t off, uint32_t v) {
    buf[off] = static_cast<uint8_t>((v >> 24) & 0xFFu);
    buf[off + 1] = static_cast<uint8_t>((v >> 16) & 0xFFu);
    buf[off + 2] = static_cast<uint8_t>((v >> 8) & 0xFFu);
    buf[off + 3] = static_cast<uint8_t>(v & 0xFFu);
  };

  std::memcpy(buf.data(), "LIVE", 4);
  wr_u32_be(0x0340u, 0xA000u);      // header_size -> data_offset = 0xA000
  wr_u32_be(0x0344u, 0x000B0000u);  // content_type = Title Update
  wr_u32_be(0x0360u, 0x4D530AA4u);  // FH2 Title ID
  buf[0x037Bu] = 0x01u;             // read_only = true
  wr_u16_le(0x037Cu, 1u);           // file_table_block_count = 1
  wr_u24_le(0x037Eu, 0u);           // file_table_block_number = 0
  wr_u32_be(0x0395u, total_blocks);
  wr_u32_be(0x03A9u, 0u);           // STFS descriptor_type = 0

  const std::string_view dname = "FH2 TU2 Synthetic";
  for (size_t i = 0; i < dname.size(); ++i) {
    buf[0x0411u + i * 2u] = 0u;
    buf[0x0411u + i * 2u + 1u] = static_cast<uint8_t>(dname[i]);
  }

  // Block 0 (backing 1 -> 0xB000): 64-byte STFS file entry for "media.zip".
  const size_t ft_off = 0xA000u + 1u * 0x1000u;
  const std::string_view fname = "media.zip";
  std::memcpy(buf.data() + ft_off, fname.data(), fname.size());
  buf[ft_off + 0x28u] = static_cast<uint8_t>(fname.size() | 0x40u);  // contiguous file
  wr_u24_le(ft_off + 0x29u, std::max<uint32_t>(1u, data_blocks));
  wr_u24_le(ft_off + 0x2Fu, 1u);  // starting_block = 1
  buf[ft_off + 0x32u] = 0xFFu;
  buf[ft_off + 0x33u] = 0xFFu;  // parent_index = -1
  wr_u32_be(ft_off + 0x34u, static_cast<uint32_t>(media_zip_bytes.size()));

  // Blocks 1..N (backing 2..N+1 -> 0xC000): payload bytes.
  const size_t payload_off = 0xA000u + 2u * 0x1000u;
  std::memcpy(buf.data() + payload_off, media_zip_bytes.data(), media_zip_bytes.size());
  return buf;
}

void test_fh2_14_16_tu2_stfs_and_offroad_surfaces() {
  // 1. FH2-16 off-road surface profiles & material classification.
  const auto asphalt = fh2::classify_fh2_surface("Road_Asphalt_Dry");
  const auto cobble = fh2::classify_fh2_surface("Nice_Plaza_Cobblestone");
  const auto dirt = fh2::classify_fh2_surface("Castelletto_Dirt_Trail");
  const auto gravel = fh2::classify_fh2_surface("Alpine_Gravel_Pass");
  const auto vineyard = fh2::classify_fh2_surface("Montellino_Vineyard_Field");
  const auto mud = fh2::classify_fh2_surface("Storm_Mud_Mire");
  const auto water = fh2::classify_fh2_surface("Coastal_Shallow_Water");

  CHECK(asphalt.kind == fh2::Fh2SurfaceKind::kAsphalt && !asphalt.off_road && asphalt.grip_scale == 1.0f);
  CHECK(cobble.kind == fh2::Fh2SurfaceKind::kCobblestone && !cobble.off_road && cobble.bumpiness_m > asphalt.bumpiness_m);
  CHECK(dirt.kind == fh2::Fh2SurfaceKind::kDirt && dirt.off_road && dirt.grip_scale < asphalt.grip_scale);
  CHECK(gravel.kind == fh2::Fh2SurfaceKind::kGravel && gravel.off_road && gravel.dust_intensity > 0.5f);
  CHECK(vineyard.kind == fh2::Fh2SurfaceKind::kVineyardField && vineyard.off_road && vineyard.rolling_drag > dirt.rolling_drag);
  CHECK(mud.kind == fh2::Fh2SurfaceKind::kMud && mud.off_road && mud.grip_scale < dirt.grip_scale);
  CHECK(water.kind == fh2::Fh2SurfaceKind::kShallowWater && water.off_road && water.rolling_drag > mud.rolling_drag);

  // 2. FH2-14 Title Update STFS-in-ZIP overlay mount at MountLayer::kTitleUpdate (priority 30 > base disc).
  TempDir tmp("tu2_mount");
  const fs::path base_dir = tmp.path / "base";
  fs::create_directories(base_dir / "media" / "db");
  {
    std::ofstream f(base_dir / "media" / "db" / "tu_marker.txt", std::ios::binary | std::ios::trunc);
    f << "BASE_DISC_V1";
  }

  const auto media_zip = make_stored_zip({
      {"db/tu_marker.txt", str_bytes("TU2_PATCHED_V2")},
      {"gamemodes/anthem/tu2_extra.xml", str_bytes("<Tu2Patch version=\"2\"/>")},
  });
  const auto stfs_bytes = make_synthetic_tu_stfs(media_zip);
  const auto tu_zip_bytes = make_stored_zip({
      {"4D530AA4/000B0000/tu00000001_00000000", stfs_bytes},
  });
  const fs::path tu_zip_path = tmp.path / "fh2_tu2_synthetic.zip";
  {
    std::ofstream f(tu_zip_path, std::ios::binary | std::ios::trunc);
    f.write(reinterpret_cast<const char*>(tu_zip_bytes.data()), static_cast<std::streamsize>(tu_zip_bytes.size()));
  }

  fh2::Fh2GameModule mod;
  shift::vfs::VirtualFileSystem vfs;
  fh2::Fh2MountStats stats{};
  std::string err;
  CHECK(mod.mount_content(vfs, base_dir, nullptr, &err, &tu_zip_path, &stats));
  CHECK(mod.tu_mounted());
  CHECK(mod.tu_file_count() >= 3u);
  CHECK(stats.base_mounted && stats.tu_mounted);
  CHECK(stats.tu_packages_mounted == 1u);
  CHECK(stats.tu_media_zip_members == 2u);
  CHECK(stats.tu_title_id == 0x4D530AA4u);
  CHECK(stats.tu_display_name == "FH2 TU2 Synthetic");

  const auto origin = vfs.resolve_origin("media/db/tu_marker.txt");
  CHECK(origin.has_value() && origin->layer == shift::vfs::MountLayer::kTitleUpdate);
  std::vector<uint8_t> content;
  CHECK(vfs.read_file("media/db/tu_marker.txt", content, &err));
  CHECK(std::string(content.begin(), content.end()) == "TU2_PATCHED_V2");
  CHECK(vfs.exists("media/gamemodes/anthem/tu2_extra.xml"));
}

void test_fh2_24_showcases_and_festival_banners() {
  // 1. All 5 iconic FH2 Showcase event definitions.
  const auto& defs = fh2::canonical_fh2_showcases();
  CHECK(defs.size() == 5u);
  CHECK(defs[0].slug == "train" && defs[0].hub == "Castelletto");
  CHECK(defs[1].slug == "jets" && defs[1].hub == "Nice");
  CHECK(defs[2].slug == "airship" && defs[2].hub == "Sisteron");
  CHECK(defs[3].slug == "cargo_plane" && defs[3].hub == "Montellino");
  CHECK(defs[4].slug == "steam_boat" && defs[4].hub == "San Giovanni");
  for (const auto& ev : defs) {
    CHECK(!ev.title.empty() && !ev.rival_vehicle.empty() && !ev.recording_vpath.empty());
    CHECK(ev.reward_cr >= 35000u && ev.reward_xp >= 3200u);
  }

  // 2. Synthetic .fcx recording parsing + smooth waypoint interpolation + invalid rejection.
  const auto fcx_bytes = make_synthetic_fcx();
  std::vector<fh2::Fh2ShowcaseWaypoint> wps;
  std::string err;
  CHECK(fh2::parse_showcase_recording(fcx_bytes, wps, &err));
  CHECK(wps.size() == 4u);
  CHECK(std::fabs(wps.front().time_s - 0.0) < 1e-4);
  CHECK(std::fabs(wps.back().time_s - 1.5) < 1e-4);
  CHECK(wps.front().speed_mps > 25.0f && wps.front().speed_mps < 35.0f);

  const auto mid = fh2::sample_showcase_waypoints(wps, 0.75);
  CHECK(std::fabs(mid.pos[2] - 22.5f) < 0.1f);
  CHECK(std::fabs(mid.pos[1] - 0.2f) < 0.05f);

  const std::vector<uint8_t> bad_bytes = {1, 2, 3, 4};
  std::vector<fh2::Fh2ShowcaseWaypoint> bad_out;
  CHECK(!fh2::parse_showcase_recording(bad_bytes, bad_out, &err));

  // 3. Fh2ShowcaseDirector with real VFS .fcx discovery -> start, step, rival_pose, player win.
  shift::vfs::VirtualFileSystem vfs;
  auto mem = std::make_shared<shift::vfs::MemoryMount>("fh2_showcase_syn");
  mem->add_file("media/carrecordings/showcase_playercar.fcx", fcx_bytes);
  mem->add_file("media/carrecordings/showcase_displayteam_playercar.fcr", fcx_bytes);
  vfs.mount(mem, shift::vfs::MountLayer::kBaseDisc);

  fh2::Fh2ShowcaseDirector director;
  CHECK(director.load_from_vfs(vfs) == 5u);
  CHECK(director.discovered_vfs_recordings() == 2u);

  const std::array<float, 3> anchor{10.0f, 0.0f, 20.0f};
  CHECK(director.start_showcase_by_name("train", &anchor, 0.0f));
  CHECK(director.active() && !director.finished() && director.using_real_recording());
  CHECK(!director.hud_banner().empty());

  director.step(0.75, {10.0f, 0.0f, 25.0f});
  CHECK(director.active() && !director.finished());
  CHECK(director.progress_01() > 0.45f && director.progress_01() < 0.55f);
  const auto pose = director.rival_pose();
  CHECK(std::fabs(pose.pos[0] - 10.0f) < 0.2f);
  CHECK(std::fabs(pose.pos[2] - 42.5f) < 0.2f);

  // Player crosses finish before rival reaches end -> victory!
  const auto fin = director.finish_pos();
  director.step(0.25, fin);
  CHECK(director.finished() && !director.active() && director.player_won());
  CHECK(director.progress_01() == 1.0f);
  CHECK(director.hud_banner().find("VICTORY") != std::string::npos);

  // 4. Deterministic spline fallback when no VFS recordings exist (rival finishes first -> loss).
  fh2::Fh2ShowcaseDirector fallback_dir;
  CHECK(fallback_dir.start_showcase_by_name("airship"));
  CHECK(fallback_dir.active() && !fallback_dir.using_real_recording());
  const auto air_start = fallback_dir.rival_pose();
  CHECK(air_start.pos[1] > 40.0f);  // airborne dirigible altitude
  fallback_dir.step(100.0, {0.0f, 0.0f, 0.0f});
  CHECK(fallback_dir.finished() && !fallback_dir.player_won());

  // 5. Animated festival banner props generator: count, symmetry, and time-varying wind sway.
  const auto banners_t0 = fh2::build_festival_banners({1450.0f, 5.0f, -900.0f}, 0.5f, 0.0f, 8u);
  const auto banners_t1 = fh2::build_festival_banners({1450.0f, 5.0f, -900.0f}, 0.5f, 0.75f, 8u);
  CHECK(banners_t0.size() == 8u && banners_t1.size() == 8u);
  bool sway_changed = false;
  for (size_t i = 0; i < banners_t0.size(); ++i) {
    CHECK(banners_t0[i].height_m > 3.5f && banners_t0[i].height_m < 6.0f);
    CHECK(banners_t0[i].style < 4u);
    if (std::fabs(banners_t0[i].sway_rad - banners_t1[i].sway_rad) > 0.01f) {
      sway_changed = true;
    }
  }
  CHECK(sway_changed);
}

void test_fh2_15_post_processing_zones() {
  constexpr std::string_view kZonesXml = R"xml(
<?xml version="1.0" encoding="utf-8"?>
<!-- Synthetic FH2 regional post-processing zones -->
<PostProcessingZones>
  <PostProcessingZone Name="Nice_Coast" ColorGradingMap="LUT_Nice_Day" ColorGradingMapNight="LUT_Nice_Night" Fog="Nice_Coastal">
    <PostProcessingZoneTriangle>
      <PostProcessingZoneTrianglePoint posX="-500.0" posZ="-6000.0" />
      <PostProcessingZoneTrianglePoint posX="0.0" posZ="-6000.0" />
      <PostProcessingZoneTrianglePoint posX="-250.0" posZ="-5500.0" />
    </PostProcessingZoneTriangle>
  </PostProcessingZone>
  <postprocessingzone name='Sisteron_Mountain' colorgradingmap='LUT_Alps_Day' colorgradingmapnight='LUT_Alps_Night' fog='Alpine'>
    <postprocessingzonetriangle>
      <!-- Reversed winding (CW vs CCW) to verify orientation-independent hit test -->
      <postprocessingzonetrianglepoint posX="-4500.0" posZ="-2000.0"/>
      <postprocessingzonetrianglepoint posX="-4200.0" posZ="-1400.0"/>
      <postprocessingzonetrianglepoint posX="-3900.0" posZ="-2000.0"/>
    </postprocessingzonetriangle>
  </postprocessingzone>
  <PostProcessingZone Name="Montellino_Vineyard" ColorGradingMap="LUT_Tuscany_Day" ColorGradingMapNight="LUT_Tuscany_Night" Fog="Tuscan">
    <PostProcessingZoneTriangle>
      <PostProcessingZoneTrianglePoint posX="8600.0" posZ="-3100.0" />
      <PostProcessingZoneTrianglePoint posX="9200.0" posZ="-3100.0" />
      <PostProcessingZoneTrianglePoint posX="8900.0" posZ="-2500.0" />
    </PostProcessingZoneTriangle>
  </PostProcessingZone>
  <PostProcessingZone Name="Fogsville_Tunnel" ColorGradingMap="LUT_Tunnel" ColorGradingMapNight="LUT_Tunnel" Fog="Fogsville">
    <PostProcessingZoneTriangle>
      <PostProcessingZoneTrianglePoint posX="100.0" posZ="100.0" />
      <PostProcessingZoneTrianglePoint posX="300.0" posZ="100.0" />
      <PostProcessingZoneTrianglePoint posX="200.0" posZ="300.0" />
    </PostProcessingZoneTriangle>
  </PostProcessingZone>
</PostProcessingZones>
)xml";

  std::vector<world::WorldPostZone> zones;
  CHECK(world::parse_post_processing_zones_xml(kZonesXml, zones));
  CHECK(zones.size() == 4u);
  CHECK(zones[0].name == "Nice_Coast");
  CHECK(zones[0].color_grading_day == "LUT_Nice_Day");
  CHECK(zones[0].color_grading_night == "LUT_Nice_Night");
  CHECK(zones[0].fog_preset == "Nice_Coastal");
  CHECK(zones[0].triangles_xz.size() == 1u);

  // Coastal Riviera / Nice sampling
  const auto riviera = world::sample_post_processing_zones(zones, -250.0, -5800.0);
  CHECK(riviera.matched);
  CHECK(riviera.zone_name == "Nice_Coast");
  CHECK(std::fabs(riviera.tint_rgb[0] - 1.03f) < 1e-4f);
  CHECK(std::fabs(riviera.tint_rgb[1] - 1.01f) < 1e-4f);
  CHECK(std::fabs(riviera.tint_rgb[2] - 0.97f) < 1e-4f);
  CHECK(std::fabs(riviera.fog_rgb[0] - 0.72f) < 1e-4f);
  CHECK(std::fabs(riviera.fog_rgb[1] - 0.87f) < 1e-4f);
  CHECK(std::fabs(riviera.fog_rgb[2] - 0.96f) < 1e-4f);
  CHECK(std::fabs(riviera.fog_density - 0.85f) < 1e-4f);
  CHECK(std::fabs(riviera.warmth - 0.08f) < 1e-4f);
  CHECK(std::fabs(riviera.saturation - 1.08f) < 1e-4f);

  // Alpine / Sisteron sampling (reversed triangle winding)
  const auto alpine = world::sample_post_processing_zones(zones, -4200.0, -1800.0);
  CHECK(alpine.matched);
  CHECK(alpine.zone_name == "Sisteron_Mountain");
  CHECK(std::fabs(alpine.tint_rgb[0] - 0.97f) < 1e-4f);
  CHECK(std::fabs(alpine.tint_rgb[1] - 1.00f) < 1e-4f);
  CHECK(std::fabs(alpine.tint_rgb[2] - 1.05f) < 1e-4f);
  CHECK(std::fabs(alpine.fog_rgb[0] - 0.70f) < 1e-4f);
  CHECK(std::fabs(alpine.fog_rgb[1] - 0.82f) < 1e-4f);
  CHECK(std::fabs(alpine.fog_rgb[2] - 0.96f) < 1e-4f);
  CHECK(std::fabs(alpine.fog_density - 0.92f) < 1e-4f);
  CHECK(std::fabs(alpine.warmth - (-0.05f)) < 1e-4f);
  CHECK(std::fabs(alpine.saturation - 1.04f) < 1e-4f);

  // Tuscany / Montellino sampling
  const auto tuscany = world::sample_post_processing_zones(zones, 8900.0, -2900.0);
  CHECK(tuscany.matched);
  CHECK(tuscany.zone_name == "Montellino_Vineyard");
  CHECK(std::fabs(tuscany.tint_rgb[0] - 1.06f) < 1e-4f);
  CHECK(std::fabs(tuscany.tint_rgb[1] - 1.01f) < 1e-4f);
  CHECK(std::fabs(tuscany.tint_rgb[2] - 0.93f) < 1e-4f);
  CHECK(std::fabs(tuscany.fog_rgb[0] - 0.82f) < 1e-4f);
  CHECK(std::fabs(tuscany.fog_rgb[1] - 0.86f) < 1e-4f);
  CHECK(std::fabs(tuscany.fog_rgb[2] - 0.90f) < 1e-4f);
  CHECK(std::fabs(tuscany.fog_density - 0.95f) < 1e-4f);
  CHECK(std::fabs(tuscany.warmth - 0.12f) < 1e-4f);
  CHECK(std::fabs(tuscany.saturation - 1.10f) < 1e-4f);

  // Tunnel / Fogsville elevated fog density
  const auto tunnel = world::sample_post_processing_zones(zones, 200.0, 180.0);
  CHECK(tunnel.matched);
  CHECK(tunnel.zone_name == "Fogsville_Tunnel");
  CHECK(std::fabs(tunnel.fog_density - 1.25f) < 1e-4f);

  // Outside all triangles -> unmatched default
  const auto miss = world::sample_post_processing_zones(zones, 50000.0, 50000.0);
  CHECK(!miss.matched);
  CHECK(miss.zone_name.empty());
  CHECK(std::fabs(miss.fog_density - 1.0f) < 1e-4f);

  // Empty XML returns false
  std::vector<world::WorldPostZone> empty_zones;
  CHECK(!world::parse_post_processing_zones_xml("<!-- empty -->", empty_zones));
  CHECK(empty_zones.empty());

  // OpenWorldBackend VFS integration: parses media/tracks/anthem/ribbon_00/postprocessingzones_safe.xml
  shift::vfs::VirtualFileSystem vfs;
  auto mem = std::make_shared<shift::vfs::MemoryMount>("synth_pp");
  mem->add_file("media/tracks/anthem/ribbon_00/postprocessingzones_safe.xml", str_bytes(kZonesXml));
  vfs.mount(mem, shift::vfs::MountLayer::kBaseDisc);

  world::WorldManifest m = world::make_fh2_anthem_manifest();
  m.is_showroom = true;  // allow opening without synthetic .col binary
  world::OpenWorldBackend backend;
  CHECK(backend.open_from_vfs(vfs, m));
  const world::IWorldBackend& iface = backend;
  CHECK(iface.post_zone_count() == 4u);
  const auto via_iface = iface.sample_post_zone(-250.0, -5800.0);
  CHECK(via_iface.matched && via_iface.zone_name == "Nice_Coast");
  CHECK(std::fabs(via_iface.warmth - 0.08f) < 1e-4f);
}

std::vector<uint8_t> make_synthetic_xex2_header(uint32_t title_id) {
  std::vector<uint8_t> buf(0x60u, 0u);
  std::memcpy(buf.data(), "XEX2", 4);
  auto wr_be = [&](size_t off, uint32_t v) {
    buf[off] = static_cast<uint8_t>((v >> 24) & 0xFFu);
    buf[off + 1] = static_cast<uint8_t>((v >> 16) & 0xFFu);
    buf[off + 2] = static_cast<uint8_t>((v >> 8) & 0xFFu);
    buf[off + 3] = static_cast<uint8_t>(v & 0xFFu);
  };
  wr_be(0x14u, 1u);           // 1 optional header
  wr_be(0x18u, 0x00040006u);  // Execution Info key
  wr_be(0x1Cu, 0x30u);        // Execution Info offset
  wr_be(0x3Cu, title_id);     // title_id at offset + 12
  return buf;
}

void test_fh2_21_opening_sequence() {
  TempDir tmp("opening_seq");
  shift::vfs::VirtualFileSystem vfs;
  vfs.mount(make_synthetic_fh2_mount(), shift::vfs::MountLayer::kBaseDisc);

  fh2::Fh2OpenWorldSession session;
  std::string err;
  CHECK(session.init(vfs, tmp.path, &err));
  CHECK(session.initialized());

  session.start_opening_sequence();
  CHECK(session.opening().stage() == fh2::Fh2OpeningStage::kSplashIntros);
  CHECK(!session.opening().is_completed());
  CHECK(session.opening().active_video_vpath() == "Media/ui/Videos/splash_intros/Forza_Intro.wmv");
  CHECK(session.opening().cover_car_media() == "LAM_Huracan_15");
  CHECK(session.active_car_media() == "LAM_Huracan_15");

  CHECK(session.opening().advance_stage());
  CHECK(session.opening().stage() == fh2::Fh2OpeningStage::kPressStart);
  CHECK(session.opening().active_video_vpath() == "Media/ui/Videos/PressStart.wmv");

  CHECK(session.opening().advance_stage());
  CHECK(session.opening().stage() == fh2::Fh2OpeningStage::kToneVideo);
  CHECK(session.opening().active_video_vpath() == "Media/ui/Videos/anthem/ToneVideo.wmv");

  CHECK(session.opening().advance_stage());
  CHECK(session.opening().stage() == fh2::Fh2OpeningStage::kHuracanArrivalDrive);
  CHECK(session.opening().active_video_vpath().empty());
  CHECK(session.opening().cover_car_media() == "LAM_Huracan_15");

  CHECK(session.opening().advance_stage());
  CHECK(session.opening().stage() == fh2::Fh2OpeningStage::kStarterCarChoice);
  const auto& starters = session.opening().starter_options();
  CHECK(starters.size() == 3u);
  CHECK(starters[0].media_name == "CHE_CamaroSS_69" && starters[0].year == 1969);
  CHECK(starters[1].media_name == "BMW_Z4_11" && starters[1].year == 2011);
  CHECK(starters[2].media_name == "TOY_SupraRZ_98" && starters[2].year == 1998);
  CHECK(fh2::Fh2OpeningSequence::video_vpath_for_stage(fh2::Fh2OpeningStage::kRoadTripBriefing) ==
        "Media/ui/Videos/anthem/FestivalArrive.wmv");

  // Out-of-bounds starter index rejected.
  CHECK(!session.select_starter_car(99));

  // Selecting starter 0 (1969 Camaro SS) adds car to garage, activates it, kicks off Nice Road Trip, and completes.
  const size_t garage_before = session.garage().cars.size();
  CHECK(session.select_starter_car(0));
  CHECK(session.opening().is_completed());
  CHECK(session.opening().stage() == fh2::Fh2OpeningStage::kCompleted);
  CHECK(session.opening().selected_starter() != nullptr);
  CHECK(session.opening().selected_starter()->media_name == "CHE_CamaroSS_69");
  CHECK(session.active_car_media() == "CHE_CamaroSS_69");
  CHECK(session.garage().cars.size() == garage_before + 1u);
  CHECK(session.garage().selected_car() != nullptr);
  CHECK(session.road_trip().state().active);
  CHECK(session.road_trip().active_hub() != nullptr);
  CHECK(session.road_trip().active_hub()->key == "nice");
  CHECK(session.road_trip().state().distance_remaining_m > 100.0);

  // Completed sequence refuses further stage advance or re-selection.
  CHECK(!session.opening().advance_stage());
  CHECK(!session.select_starter_car(1));

  // Standalone sequence inspection of kRoadTripBriefing video path before final completion.
  fh2::Fh2OpeningSequence standalone;
  CHECK(standalone.select_starter_car(2, false));
  CHECK(standalone.stage() == fh2::Fh2OpeningStage::kRoadTripBriefing);
  CHECK(standalone.active_video_vpath() == "Media/ui/Videos/anthem/FestivalArrive.wmv");
  CHECK(standalone.advance_stage());
  CHECK(standalone.is_completed());
}

void test_fh2_36_fast_and_furious_standalone() {
  CHECK(fh2::kFh2BaseTitleId == 0x4D530AA4u);
  CHECK(fh2::kFh2FastAndFuriousTitleId == 0x4D530AB5u);

  // 1. Base FH2 VFS defaults cleanly to kBase.
  {
    shift::vfs::VirtualFileSystem base_vfs;
    auto mem = make_synthetic_fh2_mount();
    mem->add_file("default.xex", make_synthetic_xex2_header(fh2::kFh2BaseTitleId));
    base_vfs.mount(mem, shift::vfs::MountLayer::kBaseDisc);
    CHECK(fh2::detect_fh2_edition(base_vfs) == fh2::Fh2EditionKind::kBase);
  }

  // 2. Detection via Title ID 4D530AB5 manifest file.
  {
    shift::vfs::VirtualFileSystem fnf_manifest_vfs;
    auto mem = make_synthetic_fh2_mount();
    mem->add_text("title.manifest", "TitleID=4D530AB5\nName=Forza Horizon 2 Presents Fast & Furious\n");
    fnf_manifest_vfs.mount(mem, shift::vfs::MountLayer::kBaseDisc);
    CHECK(fh2::detect_fh2_edition(fnf_manifest_vfs) == fh2::Fh2EditionKind::kFastAndFurious);
  }

  // 3. Detection via F&F hero car media asset path.
  {
    shift::vfs::VirtualFileSystem fnf_car_vfs;
    auto mem = make_synthetic_fh2_mount();
    mem->add_file("media/cars/DOD_ChargerRT_70_FnF/car.zip", str_bytes("fnf_car"));
    fnf_car_vfs.mount(mem, shift::vfs::MountLayer::kBaseDisc);
    CHECK(fh2::detect_fh2_edition(fnf_car_vfs) == fh2::Fh2EditionKind::kFastAndFurious);
  }

  // 4. Detection via XEX2 4D530AB5 header + full 10/10 Tej Parker standalone campaign completion.
  TempDir tmp("fnf_campaign");
  shift::vfs::VirtualFileSystem fnf_vfs;
  auto mem = make_synthetic_fh2_mount();
  mem->add_file("default.xex", make_synthetic_xex2_header(fh2::kFh2FastAndFuriousTitleId));
  fnf_vfs.mount(mem, shift::vfs::MountLayer::kBaseDisc);
  CHECK(fh2::detect_fh2_edition(fnf_vfs) == fh2::Fh2EditionKind::kFastAndFurious);

  fh2::Fh2OpenWorldSession session;
  std::string err;
  CHECK(session.init(fnf_vfs, tmp.path, &err));
  CHECK(session.edition() == fh2::Fh2EditionKind::kFastAndFurious);
  CHECK(session.fnf_events().size() == 10u);
  CHECK(session.fnf_completed_count() == 0u);
  CHECK(!session.fnf_campaign_completed());
  CHECK(session.fnf_events()[0].hero_car_media == "DOD_ChargerRT_70_FnF");
  CHECK(session.fnf_events()[1].hero_car_media == "TOY_Supra_98_FnF");
  CHECK(session.fnf_events()[9].hero_car_media == "BUG_VeyronSS_11_FnF");

  CHECK(!session.complete_fnf_event(-1));
  CHECK(!session.complete_fnf_event(10));

  const int64_t start_credits = session.progression().credits();
  int64_t expected_reward_sum = 0;
  for (int i = 0; i < 10; ++i) {
    expected_reward_sum += session.fnf_events()[static_cast<size_t>(i)].reward_cr;
    CHECK(session.complete_fnf_event(i));
    CHECK(session.fnf_events()[static_cast<size_t>(i)].completed);
    CHECK(!session.complete_fnf_event(i));  // idempotent
  }
  CHECK(session.fnf_completed_count() == 10u);
  CHECK(session.fnf_campaign_completed());
  CHECK(session.progression().credits() >= start_credits + expected_reward_sum);
  CHECK(session.active_car_media() == "BUG_VeyronSS_11_FnF");

  const auto hud = session.hud_summary();
  CHECK(hud.edition == fh2::Fh2EditionKind::kFastAndFurious);
  CHECK(hud.fnf_events_completed == 10);
  CHECK(hud.fnf_events_total == 10);
}

int run_corpus() {
  const char* iso_env = std::getenv("SHIFT_FH2_ISO");
  if (!iso_env || !*iso_env) iso_env = std::getenv("SHIFT_FH2_ROOT");
  if (!iso_env || !*iso_env) {
    std::printf("fh2_gameplay_tests --corpus: SHIFT_FH2_ISO/SHIFT_FH2_ROOT unset, skipping\n");
    return 77;
  }
  const fs::path iso_path(iso_env);
  std::error_code ec;
  if (!fs::exists(iso_path, ec)) {
    std::printf("fh2_gameplay_tests --corpus: SHIFT_FH2_ISO/SHIFT_FH2_ROOT path does not exist, skipping\n");
    return 77;
  }

  fs::path tu_path;
  const char* tu_env = std::getenv("SHIFT_FH2_TU");
  if (tu_env && *tu_env && fs::exists(fs::path(tu_env), ec)) {
    tu_path = fs::path(tu_env);
  }

  fh2::Fh2GameModule mod;
  shift::vfs::VirtualFileSystem vfs;
  fh2::Fh2MountStats mount_stats{};
  std::string err;
  CHECK(mod.mount_content(vfs, iso_path, nullptr, &err, tu_path.empty() ? nullptr : &tu_path, &mount_stats));
  if (!tu_path.empty()) {
    CHECK(mod.tu_mounted());
    CHECK(mod.tu_file_count() > 0u);
    CHECK(mount_stats.tu_packages_mounted >= 1u);
    const auto db_origin = vfs.resolve_origin("media/db/gamedb.slt");
    CHECK(db_origin.has_value() && db_origin->layer == shift::vfs::MountLayer::kTitleUpdate);
  }

  // 1. Validate FH2 Catalog from real gamedb.slt + gamemodes.zip + carchallenges.zip.
  fh2::Fh2Catalog cat;
  CHECK(cat.load_from_vfs(vfs, &err));
  CHECK(cat.stats.used_db);
  CHECK(cat.stats.db_tables_found >= 6u);
  CHECK(cat.hubs.size() == 6u);
  CHECK(cat.perks.size() == 25u);
  CHECK(cat.bucket_lists.size() >= 30u);
  CHECK(cat.bonus_boards.size() >= 150u);
  CHECK(cat.barn_finds.size() >= 10u);

  // 2. Validate real Anthem.nav & GPS routing.
  fh2::Fh2NavigationSystem nav;
  CHECK(nav.load_from_vfs(vfs, 2014, &err));
  CHECK(nav.ready());
  CHECK(nav.nav().nodes.size() > 1000u);
  CHECK(nav.roads().roads().size() > 100u);
  CHECK(nav.gps_solver().ready());

  // 3. Validate Car Meet .fcx recording playback when present on disc.
  fh2::Fh2CarMeetManager meets;
  meets.init(cat.hubs, &vfs);
  CHECK(meets.enter_car_meet("nice", &vfs));
  for (size_t i = 0; i < meets.showcase_builds().size(); ++i) {
    if (meets.showcase_builds()[i].has_recording) {
      const auto pose = meets.sample_showcase_pose(i, 0.5f);
      CHECK(pose.valid);
      break;
    }
  }

  // 4. Validate real FH2 disc .fcx/.fcr Showcase Event discovery & playback (FH2-24).
  fh2::Fh2ShowcaseDirector showcases;
  const size_t paired = showcases.load_from_vfs(vfs);
  CHECK(showcases.discovered_vfs_recordings() > 0u);
  CHECK(paired == 5u);
  CHECK(showcases.start_showcase_by_name("jets"));
  CHECK(showcases.active() && showcases.using_real_recording());
  const auto p0 = showcases.rival_pose();
  showcases.step(2.0, {0.0f, 0.0f, 0.0f});
  const auto p1 = showcases.rival_pose();
  CHECK(std::hypot(p1.pos[0] - p0.pos[0], p1.pos[2] - p0.pos[2]) > 0.1f);

  if (g_failures) {
    std::fprintf(stderr, "fh2_gameplay_tests --corpus: %d failure(s)\n", g_failures);
    return 1;
  }
  std::printf(
      "fh2_gameplay_tests --corpus: passed (tables=%zu, xmls=%zu, nav_nodes=%zu, roads=%zu, tu_files=%zu, fcx=%zu)\n",
      cat.stats.db_tables_found, cat.stats.xml_files_loaded, nav.nav().nodes.size(), nav.roads().roads().size(),
      mount_stats.tu_file_count, showcases.discovered_vfs_recordings());
  return 0;
}

}  // namespace

int main(int argc, char** argv) {
  for (int i = 1; i < argc; ++i) {
    if (std::string_view(argv[i]) == "--corpus") {
      return run_corpus();
    }
  }

  test_fh2_19_navigation_traffic_drivatars();
  test_fh2_22_23_road_trips_and_championships();
  test_fh2_25_bucket_lists_and_car_challenges();
  test_fh2_26_perks_skills_wheelspin_progression();
  test_fh2_27_collectibles_and_car_meets();
  test_fh2_28_save_persistence_and_lavender_importer();
  test_fh2_14_16_tu2_stfs_and_offroad_surfaces();
  test_fh2_24_showcases_and_festival_banners();
  test_fh2_15_post_processing_zones();
  test_fh2_21_opening_sequence();
  test_fh2_36_fast_and_furious_standalone();

  if (g_failures) {
    std::fprintf(stderr, "fh2_gameplay_tests: %d failure(s)\n", g_failures);
    return 1;
  }
  std::printf("fh2_gameplay_tests: all synthetic Pillar 3A checks passed\n");
  return 0;
}
