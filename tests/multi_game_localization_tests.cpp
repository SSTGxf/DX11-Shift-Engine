// Unit tests for Track 1A / 4A: Multi-title `.str` localization resolver (FM3-37, FH2-33, FH2-34, UI-11).
//
// Synthetic CI mode (default): builds LSB2 big-endian and 2BSL little-endian `.str`
// binary tables and stored ZIP archives purely in memory — zero external game files.
//
// Optional `--corpus` mode (CTest label `corpus`, exits 77 when env vars/args unset):
// mounts real FM3 / FH2 / FH1 discs or ISOs supplied via SHIFT_FM3_ROOT / SHIFT_FM3_ISO,
// SHIFT_FH2_ROOT / SHIFT_FH2_ISO, SHIFT_FH1_ROOT / SHIFT_GAME_ROOT (or --fm3 / --fh2 /
// --fh1) and verifies real `.str` table loading and `gamedb.slt` resolution.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "fh1data/archive.h"
#include "fh1data/stringtables.h"
#include "shift/catalog/racing_catalog.h"
#include "shift/catalog/string_table_resolver.h"
#include "shift/vfs/vfs.h"

namespace {

namespace fs = std::filesystem;

int g_failures = 0;

void check(bool cond, const char* expr, int line) {
  if (!cond) {
    std::fprintf(stderr, "FAIL line %d: %s\n", line, expr);
    ++g_failures;
  }
}

#define CHECK(expr) check(static_cast<bool>(expr), #expr, __LINE__)

void push_u16_be(std::vector<uint8_t>& out, uint16_t v) {
  out.push_back(static_cast<uint8_t>((v >> 8) & 0xFFu));
  out.push_back(static_cast<uint8_t>(v & 0xFFu));
}

void push_u32_be(std::vector<uint8_t>& out, uint32_t v) {
  out.push_back(static_cast<uint8_t>((v >> 24) & 0xFFu));
  out.push_back(static_cast<uint8_t>((v >> 16) & 0xFFu));
  out.push_back(static_cast<uint8_t>((v >> 8) & 0xFFu));
  out.push_back(static_cast<uint8_t>(v & 0xFFu));
}

void push_u16_le(std::vector<uint8_t>& out, uint16_t v) {
  out.push_back(static_cast<uint8_t>(v & 0xFFu));
  out.push_back(static_cast<uint8_t>((v >> 8) & 0xFFu));
}

void push_u32_le(std::vector<uint8_t>& out, uint32_t v) {
  out.push_back(static_cast<uint8_t>(v & 0xFFu));
  out.push_back(static_cast<uint8_t>((v >> 8) & 0xFFu));
  out.push_back(static_cast<uint8_t>((v >> 16) & 0xFFu));
  out.push_back(static_cast<uint8_t>((v >> 24) & 0xFFu));
}

void put_u16_le(std::vector<uint8_t>& buf, size_t off, uint16_t v) {
  buf[off + 0] = static_cast<uint8_t>(v & 0xFFu);
  buf[off + 1] = static_cast<uint8_t>((v >> 8) & 0xFFu);
}

void put_u32_le(std::vector<uint8_t>& buf, size_t off, uint32_t v) {
  buf[off + 0] = static_cast<uint8_t>(v & 0xFFu);
  buf[off + 1] = static_cast<uint8_t>((v >> 8) & 0xFFu);
  buf[off + 2] = static_cast<uint8_t>((v >> 16) & 0xFFu);
  buf[off + 3] = static_cast<uint8_t>((v >> 24) & 0xFFu);
}

std::string make_packed_ref(std::string_view table_name, std::string_view key_name) {
  const uint32_t n =
      (static_cast<uint32_t>(fh1::string_hash(table_name)) << 16) | static_cast<uint32_t>(fh1::string_hash(key_name));
  return "_&" + std::to_string(n);
}

// Builds a valid big-endian ForzaTech LSB2 `.str` binary table from (id_name, utf16_text) pairs.
std::vector<uint8_t> build_lsb2_be(const std::vector<std::pair<std::string, std::u16string>>& items) {
  std::vector<std::pair<uint16_t, std::u16string>> sorted;
  sorted.reserve(items.size());
  for (const auto& [k, v] : items) sorted.emplace_back(fh1::string_hash(k), v);
  std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) { return a.first < b.first; });

  std::vector<uint16_t> pool;
  std::vector<uint32_t> offsets;
  offsets.reserve(sorted.size());
  for (const auto& kv : sorted) {
    offsets.push_back(static_cast<uint32_t>(pool.size()));
    for (char16_t ch : kv.second) pool.push_back(static_cast<uint16_t>(ch));
    pool.push_back(0);
  }

  constexpr uint32_t kStringsOffset = 36u;
  const uint32_t chunk_size =
      8u + 6u * static_cast<uint32_t>(sorted.size() + 1) + 2u * static_cast<uint32_t>(pool.size());

  std::vector<uint8_t> out;
  out.reserve(kStringsOffset + chunk_size);
  out.push_back('L');
  out.push_back('S');
  out.push_back('B');
  out.push_back('2');
  push_u32_be(out, 0x01000000u);
  push_u32_be(out, 0x02000000u);
  push_u32_be(out, kStringsOffset);
  push_u32_be(out, 4u);
  while (out.size() < kStringsOffset) out.push_back(0);

  push_u32_be(out, chunk_size);
  push_u32_be(out, static_cast<uint32_t>(sorted.size()));
  for (size_t i = 0; i < sorted.size(); ++i) {
    push_u16_be(out, sorted[i].first);
    push_u32_be(out, offsets[i]);
  }
  // Sentinel entry.
  push_u16_be(out, 0xFFFFu);
  push_u32_be(out, static_cast<uint32_t>(pool.size()));
  for (uint16_t w : pool) push_u16_be(out, w);
  return out;
}

// Builds a little-endian 2BSL `.str` variant to verify LE fallback parsing.
std::vector<uint8_t> build_lsb2_le(const std::vector<std::pair<std::string, std::u16string>>& items) {
  std::vector<std::pair<uint16_t, std::u16string>> sorted;
  sorted.reserve(items.size());
  for (const auto& [k, v] : items) sorted.emplace_back(fh1::string_hash(k), v);
  std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) { return a.first < b.first; });

  std::vector<uint16_t> pool;
  std::vector<uint32_t> offsets;
  offsets.reserve(sorted.size());
  for (const auto& kv : sorted) {
    offsets.push_back(static_cast<uint32_t>(pool.size()));
    for (char16_t ch : kv.second) pool.push_back(static_cast<uint16_t>(ch));
    pool.push_back(0);
  }

  constexpr uint32_t kStringsOffset = 24u;
  const uint32_t chunk_size =
      8u + 6u * static_cast<uint32_t>(sorted.size() + 1) + 2u * static_cast<uint32_t>(pool.size());

  std::vector<uint8_t> out;
  out.reserve(kStringsOffset + chunk_size);
  out.push_back('2');
  out.push_back('B');
  out.push_back('S');
  out.push_back('L');
  push_u32_le(out, 1u);
  push_u32_le(out, 2u);
  push_u32_le(out, kStringsOffset);
  push_u32_le(out, 0u);
  while (out.size() < kStringsOffset) out.push_back(0);

  push_u32_le(out, chunk_size);
  push_u32_le(out, static_cast<uint32_t>(sorted.size()));
  for (size_t i = 0; i < sorted.size(); ++i) {
    push_u16_le(out, sorted[i].first);
    push_u32_le(out, offsets[i]);
  }
  push_u16_le(out, 0xFFFFu);
  push_u32_le(out, static_cast<uint32_t>(pool.size()));
  for (uint16_t w : pool) push_u16_le(out, w);
  return out;
}

// Builds a minimal valid stored ZIP archive (method 0) in memory.
std::vector<uint8_t> make_stored_zip(const std::vector<std::pair<std::string, std::vector<uint8_t>>>& files) {
  std::vector<uint8_t> out;
  struct CdEntry {
    std::string name;
    uint32_t crc = 0;
    uint32_t size = 0;
    uint32_t local_off = 0;
  };
  std::vector<CdEntry> cd;
  cd.reserve(files.size());

  for (const auto& [name, data] : files) {
    const uint32_t local_off = static_cast<uint32_t>(out.size());
    const uint32_t crc = fh1::crc32(data);
    const uint32_t sz = static_cast<uint32_t>(data.size());
    const size_t base = out.size();
    out.resize(base + 30 + name.size());
    out[base + 0] = 0x50;
    out[base + 1] = 0x4B;
    out[base + 2] = 0x03;
    out[base + 3] = 0x04;
    put_u16_le(out, base + 4, 20);
    put_u16_le(out, base + 8, 0);
    put_u32_le(out, base + 14, crc);
    put_u32_le(out, base + 18, sz);
    put_u32_le(out, base + 22, sz);
    put_u16_le(out, base + 26, static_cast<uint16_t>(name.size()));
    std::memcpy(out.data() + base + 30, name.data(), name.size());
    out.insert(out.end(), data.begin(), data.end());
    cd.push_back({name, crc, sz, local_off});
  }

  const uint32_t cd_off = static_cast<uint32_t>(out.size());
  for (const auto& e : cd) {
    const size_t base = out.size();
    out.resize(base + 46 + e.name.size());
    out[base + 0] = 0x50;
    out[base + 1] = 0x4B;
    out[base + 2] = 0x01;
    out[base + 3] = 0x02;
    put_u16_le(out, base + 4, 20);
    put_u16_le(out, base + 6, 20);
    put_u16_le(out, base + 10, 0);
    put_u32_le(out, base + 16, e.crc);
    put_u32_le(out, base + 20, e.size);
    put_u32_le(out, base + 24, e.size);
    put_u16_le(out, base + 28, static_cast<uint16_t>(e.name.size()));
    put_u32_le(out, base + 42, e.local_off);
    std::memcpy(out.data() + base + 46, e.name.data(), e.name.size());
  }
  const uint32_t cd_sz = static_cast<uint32_t>(out.size() - cd_off);

  const size_t eocd = out.size();
  out.resize(eocd + 22, 0);
  out[eocd + 0] = 0x50;
  out[eocd + 1] = 0x4B;
  out[eocd + 2] = 0x05;
  out[eocd + 3] = 0x06;
  put_u16_le(out, eocd + 8, static_cast<uint16_t>(cd.size()));
  put_u16_le(out, eocd + 10, static_cast<uint16_t>(cd.size()));
  put_u32_le(out, eocd + 12, cd_sz);
  put_u32_le(out, eocd + 16, cd_off);
  return out;
}

void test_binary_parse_and_merge() {
  shift::catalog::StringTableResolver resolver;
  std::string err;

  // Reject invalid buffers.
  const std::vector<uint8_t> bad_magic = {'N', 'O', 'P', 'E', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
  CHECK(!resolver.add_table("Data_Car", bad_magic, &err));
  CHECK(!err.empty());
  CHECK(!resolver.add_table("", build_lsb2_be({{"IDS_A", u"A"}}), &err));
  CHECK(resolver.table_count() == 0);
  CHECK(resolver.entry_count() == 0);

  // Valid big-endian LSB2 table.
  const auto base_cars = build_lsb2_be({
      {"IDS_CAR_GT", u"GT"},
      {"IDS_CAR_458", u"458 Italia"},
  });
  CHECK(resolver.add_table("media/stringtables/en/Data_Car.str", base_cars, &err));
  CHECK(resolver.table_count() == 1);
  CHECK(resolver.entry_count() == 2);
  CHECK(resolver.has_table("data_car"));
  CHECK(resolver.has_table("Data_Car.str"));

  // Overlay merge into existing table: updates IDS_CAR_GT, adds IDS_CAR_R34, keeps IDS_CAR_458.
  const auto dlc_cars = build_lsb2_be({
      {"IDS_CAR_GT", u"GT Heritage Edition"},
      {"IDS_CAR_R34", u"Skyline GT-R V-Spec II"},
  });
  CHECK(resolver.add_table("Data_Car", dlc_cars, &err));
  CHECK(resolver.table_count() == 1);
  CHECK(resolver.entry_count() == 3);

  const auto r_gt = resolver.resolve(make_packed_ref("Data_Car", "IDS_CAR_GT"));
  const auto r_458 = resolver.resolve(make_packed_ref("Data_Car", "IDS_CAR_458"));
  const auto r_r34 = resolver.resolve(make_packed_ref("Data_Car", "IDS_CAR_R34"));
  CHECK(r_gt && *r_gt == "GT Heritage Edition");
  CHECK(r_458 && *r_458 == "458 Italia");
  CHECK(r_r34 && *r_r34 == "Skyline GT-R V-Spec II");

  // Little-endian 2BSL variant also parses cleanly.
  const auto le_tracks = build_lsb2_le({
      {"IDS_TRK_NUR", u"N\u00FCrburgring Nordschleife"},
  });
  CHECK(resolver.add_table("Tracks.str", le_tracks, &err));
  CHECK(resolver.table_count() == 2);
  CHECK(resolver.entry_count() == 4);
  const auto r_nur = resolver.resolve(make_packed_ref("Tracks", "IDS_TRK_NUR"));
  CHECK(r_nur && *r_nur == "N\xC3\xBCrburgring Nordschleife");
}

void test_resolve_modes_and_sanitization() {
  shift::catalog::StringTableResolver resolver;
  const auto cars = build_lsb2_be({
      {"IDS_CAR_SMART", u"  \u201CGT\u201D \u2013 Collector\u2019s\u00A0Edition\u2026\r\n  "},
      {"IDS_CAR_COUPE", u"Coup\u00E9\tGT-R  "},
  });
  const auto events = build_lsb2_be({
      {"IDS_EVT_FINALE", u"Horizon Finale \u2014 Championship"},
  });
  CHECK(resolver.add_table("Data_Car", cars));
  CHECK(resolver.add_table("Events", events));

  // Packed _&<N> reference with whitespace and typographic punctuation sanitization.
  const auto s1 = resolver.resolve("  " + make_packed_ref("Data_Car", "IDS_CAR_SMART") + "\n");
  CHECK(s1 && *s1 == "\"GT\" - Collector's Edition...");

  // Accented UTF-8 preserved while tabs/spaces collapse cleanly.
  const auto s2 = resolver.resolve(make_packed_ref("Data_Car", "IDS_CAR_COUPE"));
  CHECK(s2 && *s2 == "Coup\xC3\xA9 GT-R");

  // Direct IDS_* lookup across loaded tables.
  const auto s3 = resolver.resolve("IDS_EVT_FINALE");
  CHECK(s3 && *s3 == "Horizon Finale - Championship");

  // Qualified Table:IDS_* and Table/IDS_* forms.
  const auto s4 = resolver.resolve("Events:IDS_EVT_FINALE");
  CHECK(s4 && *s4 == "Horizon Finale - Championship");
  const auto s5 = resolver.resolve("Data_Car/IDS_CAR_COUPE");
  CHECK(s5 && *s5 == "Coup\xC3\xA9 GT-R");
  const auto s6 = resolver.resolve_in_table("Events", "IDS_EVT_FINALE");
  CHECK(s6 && *s6 == "Horizon Finale - Championship");

  // Non-keys and missing keys return std::nullopt.
  CHECK(!resolver.resolve(""));
  CHECK(!resolver.resolve("   "));
  CHECK(!resolver.resolve("2005"));
  CHECK(!resolver.resolve("Ford GT"));
  CHECK(!resolver.resolve("_&999999999"));
  CHECK(!resolver.resolve("IDS_NONEXISTENT_KEY"));
}

void test_vfs_discovery_and_layering() {
  auto mem = std::make_shared<shift::vfs::MemoryMount>("synthetic_disc");

  // Base disc Media/StringTables/EN.zip (FM3 / FH2 / FH1 layout).
  const auto en_zip = make_stored_zip({
      {"Data_Car.str", build_lsb2_be({
                           {"IDS_CAR_GT", u"GT"},
                           {"IDS_CAR_BASE_ONLY", u"Corvette Z06"},
                       })},
      {"List_CarMake.str", build_lsb2_be({
                               {"IDS_MAKE_FORD", u"Ford"},
                               {"IDS_MAKE_CHEVY", u"Chevrolet"},
                           })},
      {"Tracks.str", build_lsb2_be({
                         {"IDS_TRK_CAMINO", u"Camino Viejo de Montserrat"},
                     })},
      {"Disc2Strings.str", build_lsb2_be({
                               {"IDS_DISC2_MSG", u"Disc 1 Placeholder"},
                           })},
  });
  mem->add_file("Media/StringTables/EN.zip", en_zip);

  // Multi-language FR.zip for language overlay test.
  const auto fr_zip = make_stored_zip({
      {"Tracks.str", build_lsb2_be({
                         {"IDS_TRK_CAMINO", u"Circuit Camino Viejo"},
                     })},
  });
  mem->add_file("Media/StringTables/FR.zip", fr_zip);

  // DLC priority zips: pri_65 must override pri_50, and only matching language subdir loads.
  const auto pri50 = make_stored_zip({
      {"EN/Data_Car.str", build_lsb2_be({
                              {"IDS_CAR_GT", u"GT (Pri 50)"},
                              {"IDS_CAR_DLC50", u"FXX Evoluzione"},
                          })},
      {"FR/Data_Car.str", build_lsb2_be({
                              {"IDS_CAR_GT", u"GT (FR Pri 50)"},
                          })},
  });
  const auto pri65 = make_stored_zip({
      {"stringtables/en/Data_Car.str", build_lsb2_be({
                                           {"IDS_CAR_GT", u"GT (Pri 65)"},
                                       })},
  });
  mem->add_file("DLCZips/stringtables_pri_50.zip", pri50);
  mem->add_file("DLCZips/stringtables_pri_65.zip", pri65);

  // Loose Disc 2 override (matching real FM3 Disc 2 Media/StringTables/<LANG>/Disc2Strings.str).
  mem->add_file("Media/StringTables/EN/Disc2Strings.str",
                build_lsb2_be({{"IDS_DISC2_MSG", u"Content Install Disc 2"}}));
  mem->add_file("Media/StringTables/FR/Disc2Strings.str",
                build_lsb2_be({{"IDS_DISC2_MSG", u"Disque d'installation 2"}}));

  // Loose UI stringtables directory.
  mem->add_file("media/ui/stringtables/en/UIExtra.str", build_lsb2_be({{"IDS_UI_PLAY", u"Race Now"}}));

  // Neutral stringtables.zip archive with nested language subdirs.
  const auto st_zip = make_stored_zip({
      {"en/Events.str", build_lsb2_be({{"IDS_EVT_CUP", u"World Tour Cup"}})},
      {"de/Events.str", build_lsb2_be({{"IDS_EVT_CUP", u"Welttournee-Pokal"}})},
  });
  mem->add_file("media/stringtables/stringtables.zip", st_zip);

  shift::vfs::VirtualFileSystem vfs;
  vfs.mount(mem, shift::vfs::MountLayer::kBaseDisc);

  // Load EN: base zip + pri_50 + pri_65 + loose Disc2 + UIExtra + stringtables.zip.
  shift::catalog::StringTableResolver en;
  const size_t loaded_en = en.load_from_vfs(vfs, "EN");
  CHECK(loaded_en >= 8);
  CHECK(en.table_count() == 6);  // Data_Car, List_CarMake, Tracks, Disc2Strings, UIExtra, Events

  // Priority verification: pri_65 > pri_50 > EN.zip, and FR did not leak into EN.
  const auto gt = en.resolve(make_packed_ref("Data_Car", "IDS_CAR_GT"));
  CHECK(gt && *gt == "GT (Pri 65)");
  const auto dlc50 = en.resolve(make_packed_ref("Data_Car", "IDS_CAR_DLC50"));
  CHECK(dlc50 && *dlc50 == "FXX Evoluzione");
  const auto base_only = en.resolve(make_packed_ref("Data_Car", "IDS_CAR_BASE_ONLY"));
  CHECK(base_only && *base_only == "Corvette Z06");
  const auto disc2 = en.resolve(make_packed_ref("Disc2Strings", "IDS_DISC2_MSG"));
  CHECK(disc2 && *disc2 == "Content Install Disc 2");
  const auto ui_play = en.resolve("IDS_UI_PLAY");
  CHECK(ui_play && *ui_play == "Race Now");
  const auto evt = en.resolve(make_packed_ref("Events", "IDS_EVT_CUP"));
  CHECK(evt && *evt == "World Tour Cup");

  // Load FR: FR overlays EN, while untranslated keys keep EN fallback.
  shift::catalog::StringTableResolver fr;
  CHECK(fr.load_from_vfs(vfs, "fr") > 0);
  const auto fr_trk = fr.resolve(make_packed_ref("Tracks", "IDS_TRK_CAMINO"));
  CHECK(fr_trk && *fr_trk == "Circuit Camino Viejo");
  const auto fr_disc2 = fr.resolve(make_packed_ref("Disc2Strings", "IDS_DISC2_MSG"));
  CHECK(fr_disc2 && *fr_disc2 == "Disque d'installation 2");
  const auto fr_fallback = fr.resolve(make_packed_ref("Data_Car", "IDS_CAR_BASE_ONLY"));
  CHECK(fr_fallback && *fr_fallback == "Corvette Z06");

  // Load DE: picks de/Events.str from stringtables.zip.
  shift::catalog::StringTableResolver de;
  CHECK(de.load_from_vfs(vfs, "DE") > 0);
  const auto de_evt = de.resolve(make_packed_ref("Events", "IDS_EVT_CUP"));
  CHECK(de_evt && *de_evt == "Welttournee-Pokal");
}

void test_catalog_name_helpers_and_fallbacks() {
  shift::catalog::StringTableResolver resolver;
  CHECK(resolver.add_table("Data_Car", build_lsb2_be({
                                           {"IDS_CAR_GT", u"GT"},
                                           {"IDS_CAR_FULL", u"Ford Focus RS"},
                                           {"IDS_CAR_YEARED", u"2005 Ford GT"},
                                       })));
  CHECK(resolver.add_table("List_CarMake", build_lsb2_be({
                                               {"IDS_MAKE_FORD", u"Ford"},
                                           })));
  CHECK(resolver.add_table("Tracks", build_lsb2_be({
                                         {"IDS_TRK_SILV", u"Silverstone Grand Prix Circuit"},
                                     })));

  const std::string ref_gt = make_packed_ref("Data_Car", "IDS_CAR_GT");
  const std::string ref_full = make_packed_ref("Data_Car", "IDS_CAR_FULL");
  const std::string ref_yeared = make_packed_ref("Data_Car", "IDS_CAR_YEARED");
  const std::string ref_ford = make_packed_ref("List_CarMake", "IDS_MAKE_FORD");
  const std::string ref_silv = make_packed_ref("Tracks", "IDS_TRK_SILV");

  // Resolved car + resolved make combines without duplication.
  CHECK(resolver.resolve_car_name(ref_gt, "FOR_GT_05", ref_ford) == "Ford GT");
  CHECK(resolver.resolve_car_name(ref_gt, "FOR_GT_05") == "GT");
  CHECK(resolver.resolve_car_name(ref_full, "FOR_FocusRS_09", ref_ford) == "Ford Focus RS");
  CHECK(resolver.resolve_car_name(ref_yeared, "FOR_GT_05", ref_ford) == "2005 Ford GT");

  for (const auto& [code, name] : std::array<std::pair<const char*, const char*>, 5>{
           {{"FOR", "Ford"}, {"ACU", "Acura"}, {"AST", "Aston Martin"}, {"LAM", "Lamborghini"}, {"BMW", "BMW"}}}) {
    resolver.register_make(code, name);
  }
  const std::string fb_car1 = resolver.resolve_car_name("_&999999999", "FOR_GT_05");
  const std::string fb_car2 = resolver.resolve_car_name("IDS_MISSING_CAR", "ACU_15_ARX01B_08");
  CHECK(fb_car1 == "Ford GT '05" && fb_car2 == "Acura 15 ARX01B '08");
  CHECK(resolver.resolve_car_name("_&1234567", "AST_DB9_05") == "Aston Martin DB9 '05");
  CHECK(resolver.resolve_car_name("_&1234567", "") == "Unknown Vehicle");
  CHECK(fb_car1.rfind("_&", 0) != 0 && fb_car1.rfind("IDS_", 0) != 0);
  CHECK(fb_car2.rfind("_&", 0) != 0 && fb_car2.rfind("IDS_", 0) != 0);

  // Make name resolution & fallback.
  CHECK(resolver.resolve_make_name(ref_ford, "FOR_GT_05") == "Ford");
  CHECK(resolver.resolve_make_name("_&999999999", "LAM_Murcielago_07") == "Lamborghini");
  CHECK(resolver.resolve_make_name("IDS_MISSING_MAKE", "BMW_M3_08") == "BMW");
  CHECK(resolver.resolve_make_name("  Ferrari  ", "FER_458_10") == "Ferrari");
  CHECK(resolver.resolve_make_name("_&999999999", "") == "Unknown");

  // Track & event resolution & fallback.
  CHECK(resolver.resolve_track_or_event_name(ref_silv, "Silverstone_GP") == "Silverstone Grand Prix Circuit");
  CHECK(resolver.resolve_track_or_event_name("_&999999999", "Silverstone_GP") == "Silverstone GP");
  CHECK(resolver.resolve_track_or_event_name("_&999999999", "Maple Valley Full") == "Maple Valley Full");
  CHECK(resolver.resolve_track_or_event_name("_&999999999", "IDS_MAPLE_VALLEY_FULL") == "Maple Valley Full");
  CHECK(resolver.resolve_track_or_event_name("_&999999999", "_&888888888") == "Unknown");
}

void test_canonical_locale_codes() {
  using R = shift::catalog::StringTableResolver;

  // English (US)
  CHECK(R::canonical_locale_code("") == "en");
  CHECK(R::canonical_locale_code("   ") == "en");
  CHECK(R::canonical_locale_code("en") == "en");
  CHECK(R::canonical_locale_code("EN") == "en");
  CHECK(R::canonical_locale_code("en-US") == "en");
  CHECK(R::canonical_locale_code("en_us") == "en");
  CHECK(R::canonical_locale_code("US") == "en");

  // English (GB)
  CHECK(R::canonical_locale_code("en-GB") == "gb");
  CHECK(R::canonical_locale_code("en_gb") == "gb");
  CHECK(R::canonical_locale_code("gb") == "gb");
  CHECK(R::canonical_locale_code("UK") == "gb");

  // Japanese -> jp
  CHECK(R::canonical_locale_code("ja") == "jp");
  CHECK(R::canonical_locale_code("JA") == "jp");
  CHECK(R::canonical_locale_code("ja-JP") == "jp");
  CHECK(R::canonical_locale_code("ja_jp") == "jp");
  CHECK(R::canonical_locale_code("jp") == "jp");

  // French -> fr
  CHECK(R::canonical_locale_code("fr") == "fr");
  CHECK(R::canonical_locale_code("fr-FR") == "fr");
  CHECK(R::canonical_locale_code("fr_fr") == "fr");
  CHECK(R::canonical_locale_code("fr-CA") == "fr");
  CHECK(R::canonical_locale_code("fr_ca") == "fr");

  // German -> de
  CHECK(R::canonical_locale_code("de") == "de");
  CHECK(R::canonical_locale_code("de-DE") == "de");
  CHECK(R::canonical_locale_code("de_de") == "de");

  // Spanish -> es / mx
  CHECK(R::canonical_locale_code("es") == "es");
  CHECK(R::canonical_locale_code("es-ES") == "es");
  CHECK(R::canonical_locale_code("es_es") == "es");
  CHECK(R::canonical_locale_code("es-MX") == "mx");
  CHECK(R::canonical_locale_code("es_mx") == "mx");
  CHECK(R::canonical_locale_code("mx") == "mx");

  // Italian -> it
  CHECK(R::canonical_locale_code("it") == "it");
  CHECK(R::canonical_locale_code("it-IT") == "it");
  CHECK(R::canonical_locale_code("it_it") == "it");

  // Portuguese -> br
  CHECK(R::canonical_locale_code("pt") == "br");
  CHECK(R::canonical_locale_code("pt-BR") == "br");
  CHECK(R::canonical_locale_code("pt_br") == "br");
  CHECK(R::canonical_locale_code("pt-PT") == "br");
  CHECK(R::canonical_locale_code("br") == "br");
  CHECK(R::canonical_locale_code("  PT_br  ") == "br");

  // Traditional Chinese -> cht
  CHECK(R::canonical_locale_code("zh") == "cht");
  CHECK(R::canonical_locale_code("zh-TW") == "cht");
  CHECK(R::canonical_locale_code("zh_tw") == "cht");
  CHECK(R::canonical_locale_code("zh-Hant") == "cht");
  CHECK(R::canonical_locale_code("zh-HK") == "cht");
  CHECK(R::canonical_locale_code("cht") == "cht");
  CHECK(R::canonical_locale_code("TC") == "cht");

  // Polish -> pl
  CHECK(R::canonical_locale_code("pl") == "pl");
  CHECK(R::canonical_locale_code("pl-PL") == "pl");
  CHECK(R::canonical_locale_code("pl_pl") == "pl");

  // Russian -> ru
  CHECK(R::canonical_locale_code("ru") == "ru");
  CHECK(R::canonical_locale_code("ru-RU") == "ru");
  CHECK(R::canonical_locale_code("ru_ru") == "ru");
}

void test_utf8_sanitization_multilocale() {
  using R = shift::catalog::StringTableResolver;

  // French (accented Latin + BOM + em-dash + control byte)
  CHECK(R::sanitize_for_ui("\xEF\xBB\xBF  Coup\xC3\xA9 \xE2\x80\x94 \xC3\x89" "dition\tSp\xC3\xA9" "ciale\x01  ") ==
        "Coup\xC3\xA9 - \xC3\x89" "dition Sp\xC3\xA9" "ciale");

  // German (umlaut + Eszett + NBSP + CRLF)
  CHECK(R::sanitize_for_ui("  N\xC3\xBCrburgring\xC2\xA0Stra\xC3\x9F" "e\r\n") ==
        "N\xC3\xBCrburgring Stra\xC3\x9F" "e");

  // Spanish (inverted exclamation + n-tilde + smart double quotes)
  CHECK(R::sanitize_for_ui("\xC2\xA1" "Espa\xC3\xB1" "a \xE2\x80\x9C" "A\xC3\xB1o\xE2\x80\x9D") ==
        "\xC2\xA1" "Espa\xC3\xB1" "a \"A\xC3\xB1o\"");

  // Italian (grave accent + en-dash + bell control byte)
  CHECK(R::sanitize_for_ui("Velocit\xC3\xA0 \xE2\x80\x93 Citt\xC3\xA0\x07") ==
        "Velocit\xC3\xA0 - Citt\xC3\xA0");

  // Portuguese (cedilla + a-tilde + tab + NBSP)
  CHECK(R::sanitize_for_ui("Acelera\xC3\xA7\xC3\xA3o\tS\xC3\xA3o\xC2\xA0Paulo") ==
        "Acelera\xC3\xA7\xC3\xA3o S\xC3\xA3o Paulo");

  // Polish (e-ogonek, s-acute, c-acute, l-stroke, o-acute, z-acute + ESC control byte)
  CHECK(R::sanitize_for_ui("Pr\xC4\x99" "dko\xC5\x9B\xC4\x87 \xC5\x82\xC3\xB3" "d\xC5\xBA\x1B") ==
        "Pr\xC4\x99" "dko\xC5\x9B\xC4\x87 \xC5\x82\xC3\xB3" "d\xC5\xBA");

  // Russian (Cyrillic De/Zhe + newline collapse)
  CHECK(R::sanitize_for_ui("\xD0\x94\xD0\xB2\xD0\xB8\xD0\xB3\xD0\xB0\xD1\x82\xD0\xB5\xD0\xBB\xD1\x8C\r\n"
                           "\xD0\x96\xD0\xB0\xD1\x80\xD0\xB0") ==
        "\xD0\x94\xD0\xB2\xD0\xB8\xD0\xB3\xD0\xB0\xD1\x82\xD0\xB5\xD0\xBB\xD1\x8C "
        "\xD0\x96\xD0\xB0\xD1\x80\xD0\xB0");

  // Japanese (Katakana + Kanji + ellipsis + control byte)
  CHECK(R::sanitize_for_ui("  \xE3\x82\xB9\xE3\x83\x94\xE3\x83\xBC\xE3\x83\x89"
                           "\xE9\x80\x9F\xE5\xBA\xA6\xE2\x80\xA6\x02") ==
        "\xE3\x82\xB9\xE3\x83\x94\xE3\x83\xBC\xE3\x83\x89\xE9\x80\x9F\xE5\xBA\xA6...");

  // Traditional Chinese (Hanzi + ZWSP + smart single quote + DEL)
  CHECK(R::sanitize_for_ui("\xE2\x80\x8B\xE6\xB8\xAC\xE9\x80\x9F\xE7\x85\xA7\xE7\x9B\xB8\xE2\x80\x99\x7F") ==
        "\xE6\xB8\xAC\xE9\x80\x9F\xE7\x85\xA7\xE7\x9B\xB8'");
}

void test_tips_and_locale_alias_layering() {
  auto mem = std::make_shared<shift::vfs::MemoryMount>("synthetic_multilocale_disc");

  mem->add_file("Media/StringTables/EN.zip",
                make_stored_zip({
                    {"Tips.str",
                     build_lsb2_be({
                         {"IDS_SpeedTrapTitle", u"Speed Trap"},
                         {"IDS_SpeedTrapTip", u"Pass through the speed camera as fast as possible."},
                     })},
                }));
  // Target locales intentionally omit IDS_SpeedTrapTip to verify EN fallback layering.
  mem->add_file("Media/StringTables/JP.zip",
                make_stored_zip({
                    {"Tips.str",
                     build_lsb2_be({
                         {"IDS_SpeedTrapTitle", u"\u30B9\u30D4\u30FC\u30C9\u30C8\u30E9\u30C3\u30D7"},
                     })},
                }));
  mem->add_file("Media/StringTables/br.zip",
                make_stored_zip({
                    {"Tips.str",
                     build_lsb2_be({
                         {"IDS_SpeedTrapTitle", u"Radar de Velocidade"},
                     })},
                }));
  mem->add_file("Media/StringTables/CHT.zip",
                make_stored_zip({
                    {"Tips.str",
                     build_lsb2_be({
                         {"IDS_SpeedTrapTitle", u"\u6E2C\u901F\u7167\u76F8"},
                     })},
                }));

  shift::vfs::VirtualFileSystem vfs;
  vfs.mount(mem, shift::vfs::MountLayer::kBaseDisc);

  // ja and ja-JP resolve to JP.zip overlaid onto EN.zip.
  for (std::string_view lang : {"ja", "ja-JP", "jp"}) {
    shift::catalog::StringTableResolver r;
    CHECK(r.load_from_vfs(vfs, lang) >= 2);
    const auto title = r.resolve("Tips:IDS_SpeedTrapTitle");
    const auto tip = r.resolve("Tips:IDS_SpeedTrapTip");
    CHECK(title && *title == "\xE3\x82\xB9\xE3\x83\x94\xE3\x83\xBC\xE3\x83\x89\xE3\x83\x88\xE3\x83\xA9\xE3\x83\x83\xE3\x83\x97");
    CHECK(tip && *tip == "Pass through the speed camera as fast as possible.");
  }

  // pt and pt-BR resolve to br.zip overlaid onto EN.zip.
  for (std::string_view lang : {"pt", "pt-BR", "br"}) {
    shift::catalog::StringTableResolver r;
    CHECK(r.load_from_vfs(vfs, lang) >= 2);
    const auto title = r.resolve("Tips:IDS_SpeedTrapTitle");
    const auto tip = r.resolve("Tips:IDS_SpeedTrapTip");
    CHECK(title && *title == "Radar de Velocidade");
    CHECK(tip && *tip == "Pass through the speed camera as fast as possible.");
  }

  // zh and zh-TW resolve to CHT.zip overlaid onto EN.zip.
  for (std::string_view lang : {"zh", "zh-TW", "zh-Hant", "cht"}) {
    shift::catalog::StringTableResolver r;
    CHECK(r.load_from_vfs(vfs, lang) >= 2);
    const auto title = r.resolve("Tips:IDS_SpeedTrapTitle");
    const auto tip = r.resolve("Tips:IDS_SpeedTrapTip");
    CHECK(title && *title == "\xE6\xB8\xAC\xE9\x80\x9F\xE7\x85\xA7\xE7\x9B\xB8");
    CHECK(tip && *tip == "Pass through the speed camera as fast as possible.");
  }
}

bool mount_path_into_vfs(shift::vfs::VirtualFileSystem& vfs, const fs::path& p, std::string* err) {
  std::error_code ec;
  if (fs::is_directory(p, ec)) {
    auto dm = shift::vfs::DirectoryMount::open(p, err);
    if (!dm) return false;
    vfs.mount(std::move(dm), shift::vfs::MountLayer::kBaseDisc);
    return true;
  }
  auto xm = shift::vfs::XisoMount::open(p, err);
  if (!xm) return false;
  vfs.mount(std::move(xm), shift::vfs::MountLayer::kBaseDisc);
  return true;
}

void verify_corpus_title(const char* label, const fs::path& disc_path) {
  shift::vfs::VirtualFileSystem vfs;
  std::string err;
  CHECK(mount_path_into_vfs(vfs, disc_path, &err));
  if (!err.empty()) {
    std::fprintf(stderr, "corpus [%s] mount error: %s\n", label, err.c_str());
    return;
  }

  shift::catalog::StringTableResolver resolver;
  const size_t loaded = resolver.load_from_vfs(vfs, "EN");
  std::printf("corpus [%s]: loaded=%zu tables=%zu entries=%zu\n", label, loaded, resolver.table_count(),
              resolver.entry_count());
  CHECK(loaded > 50);
  CHECK(resolver.table_count() > 50);
  CHECK(resolver.entry_count() > 1000);

  std::vector<uint8_t> db_bytes;
  CHECK(vfs.read_file("media/db/gamedb.slt", db_bytes, &err));
  if (db_bytes.empty()) return;

  shift::catalog::ForzaSqliteCatalog catalog;
  CHECK(catalog.open_bytes(db_bytes, {}, &err));

  size_t car_refs = 0;
  size_t car_hits = 0;
  for (const auto& car : catalog.cars()) {
    if (shift::catalog::StringTableResolver::is_unresolved_key(car.display_name)) {
      ++car_refs;
      if (resolver.resolve(car.display_name).has_value()) ++car_hits;
    }
    const auto* mk = catalog.find_make(car.make_id);
    const std::string resolved_make = resolver.resolve_make_name(mk ? mk->display_name : "", car.media_name);
    const std::string resolved_car =
        resolver.resolve_car_name(car.display_name, car.media_name, mk ? mk->display_name : "");
    CHECK(!resolved_make.empty() && !shift::catalog::StringTableResolver::is_unresolved_key(resolved_make));
    CHECK(!resolved_car.empty() && !shift::catalog::StringTableResolver::is_unresolved_key(resolved_car));
  }

  size_t trk_refs = 0;
  size_t trk_hits = 0;
  for (const auto& trk : catalog.tracks()) {
    if (shift::catalog::StringTableResolver::is_unresolved_key(trk.display_name)) {
      ++trk_refs;
      if (resolver.resolve(trk.display_name).has_value()) ++trk_hits;
    }
    const std::string name = resolver.resolve_track_or_event_name(trk.display_name, trk.media_name);
    CHECK(!name.empty() && !shift::catalog::StringTableResolver::is_unresolved_key(name));
  }

  std::printf("corpus [%s]: cars %zu/%zu resolved, tracks %zu/%zu resolved\n", label, car_hits, car_refs, trk_hits,
              trk_refs);
  CHECK(car_refs > 0 && car_hits * 10 >= car_refs * 9);
  CHECK(trk_refs > 0 && trk_hits * 10 >= trk_refs * 9);

  if (std::strcmp(label, "FH2") == 0) {
    static constexpr std::array<const char*, 10> kFh2Locales = {
        "en", "ja", "fr", "de", "es", "it", "pt", "zh", "pl", "ru",
    };
    for (const char* loc : kFh2Locales) {
      shift::catalog::StringTableResolver loc_resolver;
      const size_t loc_loaded = loc_resolver.load_from_vfs(vfs, loc);
      CHECK(loc_loaded > 0);
      CHECK(loc_resolver.table_count() > 0 && loc_resolver.entry_count() > 1000);

      const auto speed_trap_title = loc_resolver.resolve("Tips:IDS_SpeedTrapTitle");
      CHECK(speed_trap_title.has_value() && !speed_trap_title->empty() &&
            !shift::catalog::StringTableResolver::is_unresolved_key(*speed_trap_title) &&
            speed_trap_title->find("_&") == std::string::npos &&
            speed_trap_title->find("IDS_") == std::string::npos);

      size_t sample_checked = 0;
      size_t sample_raw_tokens = 0;
      std::string sample_car;
      for (const auto& car : catalog.cars()) {
        const auto* mk = catalog.find_make(car.make_id);
        const std::string resolved_car =
            loc_resolver.resolve_car_name(car.display_name, car.media_name, mk ? mk->display_name : "");
        const bool clean = !resolved_car.empty() &&
                           !shift::catalog::StringTableResolver::is_unresolved_key(resolved_car) &&
                           resolved_car.find("_&") == std::string::npos;
        if (!clean) ++sample_raw_tokens;
        if (sample_car.empty() && clean) sample_car = resolved_car;
        ++sample_checked;
      }
      CHECK(sample_checked > 0);
      CHECK(sample_raw_tokens == 0);

      const std::string canon = shift::catalog::StringTableResolver::canonical_locale_code(loc);
      std::printf(
          "corpus [FH2/%s->%s]: loaded=%zu tables=%zu entries=%zu speed_trap=\"%s\" sample_car=\"%s\" "
          "cars=%zu raw_tokens=%zu\n",
          loc, canon.c_str(), loc_loaded, loc_resolver.table_count(), loc_resolver.entry_count(),
          speed_trap_title ? speed_trap_title->c_str() : "<missing>", sample_car.c_str(), sample_checked,
          sample_raw_tokens);
    }
  }
}

int run_corpus(int argc, char** argv) {
  std::string fm3_path;
  std::string fh2_path;
  std::string fh1_path;

  if (const char* e = std::getenv("SHIFT_FM3_ROOT"); e && *e) fm3_path = e;
  if (fm3_path.empty()) {
    if (const char* e = std::getenv("SHIFT_FM3_ISO"); e && *e) fm3_path = e;
  }
  if (const char* e = std::getenv("SHIFT_FH2_ROOT"); e && *e) fh2_path = e;
  if (fh2_path.empty()) {
    if (const char* e = std::getenv("SHIFT_FH2_ISO"); e && *e) fh2_path = e;
  }
  if (const char* e = std::getenv("SHIFT_FH1_ROOT"); e && *e) fh1_path = e;
  if (fh1_path.empty()) {
    if (const char* e = std::getenv("SHIFT_GAME_ROOT"); e && *e) fh1_path = e;
  }

  for (int i = 1; i + 1 < argc; ++i) {
    if (std::strcmp(argv[i], "--fm3") == 0) fm3_path = argv[++i];
    else if (std::strcmp(argv[i], "--fh2") == 0) fh2_path = argv[++i];
    else if (std::strcmp(argv[i], "--fh1") == 0) fh1_path = argv[++i];
  }

  if (fm3_path.empty() && fh2_path.empty() && fh1_path.empty()) {
    std::printf(
        "multi_game_localization_tests --corpus: no SHIFT_FM3_ROOT/SHIFT_FM3_ISO, "
        "SHIFT_FH2_ROOT/SHIFT_FH2_ISO, or SHIFT_FH1_ROOT/SHIFT_GAME_ROOT set, skipped\n");
    return 77;
  }

  if (!fm3_path.empty()) verify_corpus_title("FM3", fm3_path);
  if (!fh2_path.empty()) verify_corpus_title("FH2", fh2_path);
  if (!fh1_path.empty()) verify_corpus_title("FH1", fh1_path);

  if (g_failures != 0) {
    std::fprintf(stderr, "multi_game_localization_tests --corpus: %d failure(s)\n", g_failures);
    return 1;
  }
  std::printf("multi_game_localization_tests --corpus: all passed\n");
  return 0;
}

}  // namespace

int main(int argc, char** argv) {
  bool corpus_mode = false;
  for (int i = 1; i < argc; ++i) {
    if (std::strcmp(argv[i], "--corpus") == 0) corpus_mode = true;
  }
  if (corpus_mode) return run_corpus(argc, argv);

  test_binary_parse_and_merge();
  test_resolve_modes_and_sanitization();
  test_vfs_discovery_and_layering();
  test_catalog_name_helpers_and_fallbacks();
  test_canonical_locale_codes();
  test_utf8_sanitization_multilocale();
  test_tips_and_locale_alias_layering();

  if (g_failures != 0) {
    std::fprintf(stderr, "multi_game_localization_tests: %d failure(s)\n", g_failures);
    return 1;
  }
  std::printf("multi_game_localization_tests: all passed\n");
  return 0;
}
