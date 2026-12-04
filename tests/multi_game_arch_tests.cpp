// Synthetic unit tests for Phase 1 (MG-1) multi-game architecture:
//   ARCH-01/02: shift_core (IGameModule, GameDescriptor, TitleRegistry, state roots)
//   ARCH-03/04: games/fh1 (Fh1GameModule cartridge)
//   ARCH-05/06/08: shift_vfs (layered VFS, XISO, nested ZIP, codecs) + Forza360Layout
//   ARCH-07: setup multi-title XEX2 & disc/ISO fingerprinting
//   ARCH-09/10/11: shift_catalog (ForzaSqliteCatalog, merge.slt, .sql patch) + parameterized EventRestrictions
//
// Also supports `--corpus` mode (CTest label `corpus`, exit 77 when env vars unset)
// to verify against local FH1 / FH2 ISO / FM3 discs without committing game data.
#include <sqlite3.h>

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "data/event_restrictions.h"
#include "fh1data/archive.h"
#include "forzatech360/layout.h"
#include "games/fh1/fh1_module.h"
#include "setup/title_fingerprint.h"
#include "shift/catalog/racing_catalog.h"
#include "shift/game_module.h"
#include "shift/title_registry.h"
#include "shift/vfs/codecs.h"
#include "shift/vfs/vfs.h"

namespace fs = std::filesystem;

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
    path = fs::temp_directory_path() / ("shift_mg1_" + std::string(tag));
    std::error_code ec;
    fs::remove_all(path, ec);
    fs::create_directories(path, ec);
  }
  ~TempDir() {
    std::error_code ec;
    fs::remove_all(path, ec);
  }
};

void write_bytes(const fs::path& p, const std::vector<uint8_t>& data) {
  std::error_code ec;
  fs::create_directories(p.parent_path(), ec);
  std::ofstream f(p, std::ios::binary | std::ios::trunc);
  if (!data.empty()) f.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
}

void write_text(const fs::path& p, std::string_view text) {
  std::vector<uint8_t> b(text.begin(), text.end());
  write_bytes(p, b);
}

void put_u16_le(std::vector<uint8_t>& buf, size_t off, uint16_t v) {
  buf[off + 0] = uint8_t(v & 0xFFu);
  buf[off + 1] = uint8_t((v >> 8) & 0xFFu);
}

void put_u32_le(std::vector<uint8_t>& buf, size_t off, uint32_t v) {
  buf[off + 0] = uint8_t(v & 0xFFu);
  buf[off + 1] = uint8_t((v >> 8) & 0xFFu);
  buf[off + 2] = uint8_t((v >> 16) & 0xFFu);
  buf[off + 3] = uint8_t((v >> 24) & 0xFFu);
}

void put_u32_be(std::vector<uint8_t>& buf, size_t off, uint32_t v) {
  buf[off + 0] = uint8_t((v >> 24) & 0xFFu);
  buf[off + 1] = uint8_t((v >> 16) & 0xFFu);
  buf[off + 2] = uint8_t((v >> 8) & 0xFFu);
  buf[off + 3] = uint8_t(v & 0xFFu);
}

// Builds a minimal valid XEX2 header containing only the Execution ID metadata.
std::vector<uint8_t> make_synthetic_xex2(uint32_t title_id, uint32_t media_id, uint8_t disc_num = 1,
                                         uint8_t disc_cnt = 1) {
  std::vector<uint8_t> buf(128, 0);
  std::memcpy(buf.data(), "XEX2", 4);
  put_u32_be(buf, 20, 1);           // 1 optional header
  put_u32_be(buf, 24, 0x00040006u); // Execution ID key
  put_u32_be(buf, 28, 64u);         // offset of 24-byte Execution ID block
  put_u32_be(buf, 64, media_id);
  put_u32_be(buf, 68, 0x00000001u);
  put_u32_be(buf, 72, 0x00000001u);
  put_u32_be(buf, 76, title_id);
  buf[80] = 0;
  buf[81] = 0;
  buf[82] = disc_num;
  buf[83] = disc_cnt;
  return buf;
}

// Builds a minimal valid stored ZIP archive with one or more files.
std::vector<uint8_t> make_stored_zip(const std::vector<std::pair<std::string, std::vector<uint8_t>>>& files) {
  std::vector<uint8_t> out;
  struct CdEntry {
    std::string name;
    uint32_t crc;
    uint32_t size;
    uint32_t local_off;
  };
  std::vector<CdEntry> cd;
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
    put_u16_le(out, base + 8, 0);  // stored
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
  const uint32_t cd_sz = static_cast<uint32_t>(out.size()) - cd_off;
  const size_t eocd = out.size();
  out.resize(eocd + 22);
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

// Builds a minimal valid trimmed GDFX/XISO image with `default.xex` + `media/db/gamedb.slt` + `media/tracks/Anthem/bin.zip`.
std::vector<uint8_t> make_synthetic_fh2_xiso() {
  constexpr size_t kSec = 2048;
  std::vector<uint8_t> iso(48 * kSec, 0);
  // Sector 32: volume descriptor
  std::memcpy(iso.data() + 32 * kSec, "MICROSOFT*XBOX*MEDIA", 20);
  put_u32_le(iso, 32 * kSec + 20, 33);   // root dir at sector 33
  put_u32_le(iso, 32 * kSec + 24, 2048); // root dir size

  // Payload files:
  const auto xex = make_synthetic_xex2(shift::kTitleIdFh2, 0x11223344u, 1, 1);
  const std::vector<uint8_t> db_stub = {'S', 'Q', 'L', 'i', 't', 'e'};
  const auto bin_zip = make_stored_zip({{"hello.txt", {'f', 'h', '2', '!'}}});
  // Sectors: 33=root, 34=media, 35=db, 36=tracks, 37=Anthem, 38=default.xex, 39=gamedb.slt, 40=bin.zip
  std::memcpy(iso.data() + 38 * kSec, xex.data(), xex.size());
  std::memcpy(iso.data() + 39 * kSec, db_stub.data(), db_stub.size());
  std::memcpy(iso.data() + 40 * kSec, bin_zip.data(), bin_zip.size());

  auto write_entry = [&](size_t sec, size_t off, uint16_t left, uint16_t right, uint32_t fsec, uint32_t fsz,
                         uint8_t attr, std::string_view name) {
    size_t p = sec * kSec + off;
    put_u16_le(iso, p + 0, left);
    put_u16_le(iso, p + 2, right);
    put_u32_le(iso, p + 4, fsec);
    put_u32_le(iso, p + 8, fsz);
    iso[p + 12] = attr;
    iso[p + 13] = static_cast<uint8_t>(name.size());
    std::memcpy(iso.data() + p + 14, name.data(), name.size());
  };

  // Root (33): "default.xex" at off 0, right -> "media" at off 32 (32/4 = 8)
  write_entry(33, 0, 0, 8, 38, static_cast<uint32_t>(xex.size()), 0x20, "default.xex");
  write_entry(33, 32, 0, 0, 34, kSec, 0x10, "media");
  // media (34): "db" at off 0, right -> "tracks" at off 24 (24/4 = 6)
  write_entry(34, 0, 0, 6, 35, kSec, 0x10, "db");
  write_entry(34, 24, 0, 0, 36, kSec, 0x10, "tracks");
  // db (35): "gamedb.slt"
  write_entry(35, 0, 0, 0, 39, static_cast<uint32_t>(db_stub.size()), 0x20, "gamedb.slt");
  // tracks (36): "Anthem"
  write_entry(36, 0, 0, 0, 37, kSec, 0x10, "Anthem");
  // Anthem (37): "bin.zip"
  write_entry(37, 0, 0, 0, 40, static_cast<uint32_t>(bin_zip.size()), 0x20, "bin.zip");
  return iso;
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

void test_core_and_registry() {
  shift::TitleRegistry reg;
  shift::games::fh1::register_all_builtin_games(reg);
  CHECK(reg.size() == 4);
  CHECK(reg.find("fh1") != nullptr);
  CHECK(reg.find("FH1")->playable_runtime_ready());
  CHECK(reg.find("forza-horizon") == reg.find("fh1"));
  CHECK(reg.find("horizon2") == reg.find("fh2"));
  CHECK(reg.find("forza3") == reg.find("fm3"));
  CHECK(reg.find("motorsport4") == reg.find("fm4"));
  CHECK(reg.find_by_title_id(shift::kTitleIdFh1) == reg.find("fh1"));
  CHECK(reg.find_by_title_id(shift::kTitleIdFh2) == reg.find("fh2"));
  CHECK(reg.find_by_title_id(shift::kTitleIdFm3) == reg.find("fm3"));
  CHECK(reg.find_by_title_id(shift::kTitleIdFm4) == reg.find("fm4"));

  // Register a synthetic non-Forza arcade racer to verify racing-only core extensibility (FUT-11..20).
  shift::GameDescriptor arcade;
  arcade.id = "demo_arcade";
  arcade.display_name = "Synthetic Arcade Racer";
  arcade.short_name = "ARC";
  arcade.platform_era = "thirdparty";
  arcade.format_family = shift::FormatFamilyKind::kThirdParty;
  arcade.world_mode = shift::WorldMode::kCircuit;
  arcade.lighting_model = shift::LightingModel::kDynamicWeather;
  arcade.ui_runtime = shift::UiRuntimeKind::kCustomRetained;
  arcade.audio_backend = shift::AudioBackendKind::kCustomPcm;
  arcade.video_codec = shift::VideoCodecKind::kGenericFfmpeg;
  arcade.physics_profile = shift::PhysicsProfileKind::kArcadeSimcade;
  arcade.capabilities.has_boost_nitrous = true;
  arcade.capabilities.has_drift_scoring = true;
  CHECK(reg.register_module(std::make_unique<shift::DescriptorGameModule>(arcade, "SYN_GT_01")));
  CHECK(reg.find("demo_arcade") != nullptr);
  CHECK(reg.find("demo_arcade")->descriptor().capabilities.has_boost_nitrous);

  // Per-game isolated state paths + FH1 legacy fallback.
  TempDir tmp("state_roots");
  const auto fm3_paths = shift::resolve_game_state_paths(tmp.path, "fm3");
  CHECK(!fm3_paths.using_legacy_fh1_layout);
  CHECK(fm3_paths.root == tmp.path / "games" / "fm3");
  CHECK(fm3_paths.saves_dir == tmp.path / "games" / "fm3" / "saves");

  // Fresh FH1 without legacy folders uses games/fh1.
  const auto fh1_fresh = shift::resolve_game_state_paths(tmp.path, "fh1");
  CHECK(!fh1_fresh.using_legacy_fh1_layout);
  CHECK(fh1_fresh.root == tmp.path / "games" / "fh1");

  // Legacy FH1 layout preserved automatically when <base>/saves exists without games/fh1.
  fs::create_directories(tmp.path / "saves");
  const auto fh1_legacy = shift::resolve_game_state_paths(tmp.path, "fh1", true);
  CHECK(fh1_legacy.using_legacy_fh1_layout);
  CHECK(fh1_legacy.root == tmp.path);
  CHECK(fh1_legacy.saves_dir == tmp.path / "saves");

  // Directory auto-detection across FH1, FH2, FM3, FM4.
  TempDir discs("detect_discs");
  write_text(discs.path / "fh1/media/db/gamedb.slt", "db");
  write_text(discs.path / "fh1/media/tracks/colorado/bin.zip", "bin");
  write_text(discs.path / "fh2/media/db/gamedb.slt", "db");
  write_text(discs.path / "fh2/media/tracks/Anthem/bin.zip", "bin");
  write_text(discs.path / "fm3/Media/DB/gamedb.slt", "db");
  write_text(discs.path / "fm3/Media/DigitalGauges/Dash_A.zip", "dg");
  write_text(discs.path / "fm3/Media/Tracks/AmalfiGP/bin.zip", "bin");
  write_text(discs.path / "fm4/Media/DB/gamedb.slt", "db");
  write_text(discs.path / "fm4/Media/Tracks/BerneseAlps/bin.zip", "bin");

  CHECK(reg.detect_from_directory(discs.path / "fh1") == reg.find("fh1"));
  CHECK(reg.detect_from_directory(discs.path / "fh2") == reg.find("fh2"));
  CHECK(reg.detect_from_directory(discs.path / "fm3") == reg.find("fm3"));
  CHECK(reg.detect_from_directory(discs.path / "fm4") == reg.find("fm4"));
}

void test_vfs_layout_and_codecs() {
  // Forza360Layout & ft360 alias
  const auto l_fh1 = ft360::forza360_layout_fh1();
  const auto l_fh2 = ft360::forza360_layout_fh2();
  const auto l_fm3 = ft360::forza360_layout_fm3();
  const auto l_fm4 = ft360::forza360_layout_fm4();
  CHECK(l_fh1.track_bin_zip("colorado") == "media/tracks/colorado/bin.zip");
  CHECK(l_fh2.expected_fpvs_version == 0x33u);
  CHECK(l_fm3.expected_carbin_minor == 0x0Du);
  CHECK(l_fm3.expected_fev_version == 0x3700u);
  CHECK(!l_fm3.uses_tiled_fiz_collision);
  CHECK(l_fm4.title_id == shift::kTitleIdFm4);

  // VFS mount priority & case folding & nested ZIP & concurrent reads.
  shift::vfs::VirtualFileSystem vfs;
  auto base = std::make_shared<shift::vfs::MemoryMount>("base");
  base->add_text("Media/DB/GameDB.SLT", "base_db");
  base->add_text("media/shared.txt", "from_base");
  auto disc2 = std::make_shared<shift::vfs::MemoryMount>("disc2");
  disc2->add_text("media/shared.txt", "from_disc2");
  disc2->add_text("media/disc2_only.txt", "d2");
  auto dlc_lo = std::make_shared<shift::vfs::MemoryMount>("dlc_50");
  dlc_lo->add_text("media/shared.txt", "from_dlc_50");
  auto dlc_hi = std::make_shared<shift::vfs::MemoryMount>("dlc_65");
  dlc_hi->add_text("media/shared.txt", "from_dlc_65");
  auto mod = std::make_shared<shift::vfs::MemoryMount>("mod");
  mod->add_text("media/shared.txt", "from_mod");
  const auto zip_data = make_stored_zip({{"inner/config.xml", {'<', 'o', 'k', '/', '>'}}});
  base->add_file("media/pack.zip", zip_data);

  vfs.mount(base, shift::vfs::MountLayer::kBaseDisc);
  vfs.mount(disc2, shift::vfs::MountLayer::kInstallDisc2);
  vfs.mount(dlc_lo, shift::vfs::MountLayer::kDlc, 50);
  vfs.mount(dlc_hi, shift::vfs::MountLayer::kDlc, 65);
  vfs.mount(mod, shift::vfs::MountLayer::kUserMod);

  std::vector<uint8_t> buf;
  CHECK(vfs.exists("MEDIA\\DB\\gamedb.slt"));
  CHECK(vfs.read_file("media/shared.txt", buf));
  CHECK(std::string(buf.begin(), buf.end()) == "from_mod");
  auto origin = vfs.resolve_origin("media/shared.txt");
  CHECK(origin && origin->layer == shift::vfs::MountLayer::kUserMod);

  vfs.unmount_layer(shift::vfs::MountLayer::kUserMod);
  CHECK(vfs.read_file("media/shared.txt", buf));
  CHECK(std::string(buf.begin(), buf.end()) == "from_dlc_65");

  CHECK(vfs.read_nested_member("media/pack.zip", "INNER\\Config.XML", buf));
  CHECK(std::string(buf.begin(), buf.end()) == "<ok/>");

  // Concurrent reads from 4 worker threads.
  std::atomic<int> ok_reads{0};
  std::vector<std::thread> threads;
  for (int t = 0; t < 4; ++t) {
    threads.emplace_back([&]() {
      std::vector<uint8_t> tmp;
      for (int i = 0; i < 64; ++i) {
        if (vfs.read_file("media/shared.txt", tmp) && tmp.size() == 11) ++ok_reads;
      }
    });
  }
  for (auto& th : threads) th.join();
  CHECK(ok_reads.load() == 256);

  // Synthetic XISO mount + nested ZIP read directly from ISO!
  TempDir tmp("xiso");
  const fs::path iso_path = tmp.path / "fh2_synth.iso";
  write_bytes(iso_path, make_synthetic_fh2_xiso());
  std::string err;
  auto xiso = shift::vfs::XisoMount::open(iso_path, &err);
  CHECK(xiso != nullptr);
  if (xiso) {
    shift::vfs::VirtualFileSystem iso_vfs;
    iso_vfs.mount(xiso, shift::vfs::MountLayer::kBaseDisc);
    CHECK(iso_vfs.exists("media/tracks/anthem/bin.zip"));
    CHECK(iso_vfs.read_nested_member("media/tracks/anthem/bin.zip", "hello.txt", buf, &err));
    CHECK(std::string(buf.begin(), buf.end()) == "fh2!");
  }

  // Codec registries (ARCH-08).
  shift::vfs::ArchiveCodecRegistry arc_reg;
  shift::vfs::register_builtin_archive_codecs(arc_reg);
  CHECK(arc_reg.find_zip_method(0) != nullptr);
  CHECK(arc_reg.find_zip_method(8) != nullptr);
  CHECK(arc_reg.find_zip_method(21) != nullptr);
  CHECK(arc_reg.find("xiso_gdfx") != nullptr);
  CHECK(arc_reg.find("stfs") != nullptr);
  const std::vector<uint8_t> stfs_hdr = {'L', 'I', 'V', 'E', 0, 0};
  CHECK(arc_reg.detect_container(stfs_hdr) == arc_reg.find("stfs"));

  shift::vfs::TextureCodecRegistry tex_reg;
  shift::vfs::register_builtin_texture_codecs(tex_reg);
  CHECK(tex_reg.find("xds_v3") != nullptr);
  CHECK(tex_reg.find("dds") != nullptr);
  CHECK(tex_reg.find("tga") != nullptr);

  // Synthetic 2x2 uncompressed 32-bit TGA decode.
  std::vector<uint8_t> tga(18 + 16, 0);
  tga[2] = 2;   // uncompressed truecolor
  put_u16_le(tga, 12, 2);
  put_u16_le(tga, 14, 2);
  tga[16] = 32;
  tga[17] = 0x20;  // top-left origin
  // BGRA pixel (0,0) = (10, 20, 30, 255) -> RGBA (30, 20, 10, 255)
  tga[18] = 10;
  tga[19] = 20;
  tga[20] = 30;
  tga[21] = 255;
  shift::vfs::DecodedTexture decoded;
  CHECK(tex_reg.decode(tga, decoded, ".tga", &err));
  CHECK(decoded.width == 2 && decoded.height == 2 && decoded.pixels[0] == 30 && decoded.pixels[2] == 10);

  // Synthetic 4x4 DXT1 DDS decode.
  std::vector<uint8_t> dds(128 + 8, 0);
  std::memcpy(dds.data(), "DDS ", 4);
  put_u32_le(dds, 12, 4);
  put_u32_le(dds, 16, 4);
  put_u32_le(dds, 28, 1);
  put_u32_le(dds, 80, 0x4u);         // DDPF_FOURCC
  put_u32_le(dds, 84, 0x31545844u);  // DXT1
  CHECK(tex_reg.decode(dds, decoded, ".dds", &err));
  CHECK(decoded.format == shift::vfs::DecodedPixelFormat::kBc1 && decoded.pixels.size() == 8);
}

void test_setup_fingerprinting() {
  // XEX2 header metadata parser.
  const auto xex_fm3 = make_synthetic_xex2(shift::kTitleIdFm3, 0x6F74359Du, 1, 2);
  setup::Xex2ExecutionId eid{};
  CHECK(setup::parse_xex2_execution_id(xex_fm3, eid));
  CHECK(eid.title_id == shift::kTitleIdFm3 && eid.media_id == 0x6F74359Du && eid.disc_number == 1 &&
        eid.disc_count == 2);

  // Directory fingerprinting for FM3 Disc 1 & Disc 2.
  TempDir tmp("fingerprint");
  write_bytes(tmp.path / "fm3_d1/default.xex", xex_fm3);
  write_text(tmp.path / "fm3_d1/Media/DB/gamedb.slt", "db");
  write_text(tmp.path / "fm3_d1/Media/Cars/AUD_R8V10_10.zip", "car");
  write_text(tmp.path / "fm3_d1/Media/Tracks/LagunaSeca/bin.zip", "track");
  write_text(tmp.path / "fm3_d1/Media/DigitalGauges/Dash_AUD_R8V10_10.zip", "dash");
  const auto fp_d1 = setup::fingerprint_directory(tmp.path / "fm3_d1");
  CHECK(fp_d1.valid && fp_d1.title == setup::DetectedTitle::kFm3Disc1 && fp_d1.game_id == "fm3" &&
        fp_d1.car_zip_count == 1 && fp_d1.has_digital_gauges);

  write_bytes(tmp.path / "fm3_d2/default.xex", make_synthetic_xex2(shift::kTitleIdFm3, 0x11111111u, 2, 2));
  write_text(tmp.path / "fm3_d2/Content/0000000000000000/4D53084D/00000002/4D53084D0CCF0030", "PIRS");
  const auto fp_d2 = setup::fingerprint_directory(tmp.path / "fm3_d2");
  CHECK(fp_d2.valid && fp_d2.title == setup::DetectedTitle::kFm3Disc2 && fp_d2.is_content_install_disc &&
        fp_d2.stfs_package_count == 1);

  // ISO fingerprinting for synthetic FH2 ISO.
  const fs::path iso_path = tmp.path / "fh2.iso";
  write_bytes(iso_path, make_synthetic_fh2_xiso());
  const auto fp_iso = setup::fingerprint_iso_path(iso_path);
  CHECK(fp_iso.valid && fp_iso.title == setup::DetectedTitle::kFh2 && fp_iso.title_id == shift::kTitleIdFh2 &&
        fp_iso.format_label == "XISO");
}

void test_catalog_and_parameterized_restrictions() {
  // Parameterized FM3 restriction rules (bit 0 = Class 1B, bit 23 = CarModel 2B, bit 34 = flag).
  const auto fm3_rules = shift::data::restriction_rules_fm3();
  const auto dec_fm3_cls = shift::data::decode_restriction_value("010000000405", fm3_rules);
  CHECK(dec_fm3_cls.ok());
  CHECK(dec_fm3_cls.set.flag34);
  CHECK(dec_fm3_cls.set.extra_fields.size() == 1 && dec_fm3_cls.set.extra_fields[0].first == 0 &&
        dec_fm3_cls.set.extra_fields[0].second == 5u);
  CHECK(shift::data::encode_restriction_value(dec_fm3_cls.set, fm3_rules) == "010000000405");
  // Same value must still be rejected by strict FH1 default rules (bit 0 unknown in FH1).
  CHECK(!shift::data::decode_restriction_value("010000000405").ok());

  // Synthetic FM3-shaped SQLite DB (2-column EventRestrictions, missing FH1 IsSelectable/IsDrivable).
  const auto fm3_db = build_sqlite_bytes(R"SQL(
    CREATE TABLE List_CarMake (ID INTEGER PRIMARY KEY, DisplayName TEXT, ManufacturerCode TEXT, CountryID INTEGER, IconPath TEXT);
    INSERT INTO List_CarMake VALUES (1, 'Audi', 'AUD', 4, 'audi.xds');
    CREATE TABLE Data_Car (Id INTEGER PRIMARY KEY, Year INTEGER, MakeID INTEGER, DisplayName TEXT, ModelShort TEXT,
                           MediaName TEXT, ClassID INTEGER, BaseCost INTEGER, PerformanceIndex INTEGER,
                           DriveTypeID INTEGER, RegionID INTEGER, CountryID INTEGER, StockWheelID INTEGER,
                           GaugeID INTEGER, CurbWeight REAL);
    INSERT INTO Data_Car VALUES (10, 2010, 1, 'R8 5.2 FSI', 'R8 V10', 'AUD_R8V10_10', 6, 150000, 580, 3, 2, 4, 1, 7, 1620.0);
    CREATE TABLE Tracks (id INTEGER PRIMARY KEY, DisplayName TEXT, ShortDisplayName TEXT, MediaName TEXT,
                         RibbonIndex INTEGER, ReverseIndex INTEGER, Length REAL, Active INTEGER);
    INSERT INTO Tracks VALUES (100, 'Laguna Seca', 'Laguna', 'LagunaSeca', 0, -1, 3602.0, 1);
    CREATE TABLE Events (Id INTEGER PRIMARY KEY, Name TEXT, Level INTEGER, CareerTypeId INTEGER,
                         NumberOfRaces INTEGER, NumberOfDrivers INTEGER, CashPrize INTEGER, TargetClass INTEGER, IsDLC INTEGER);
    INSERT INTO Events VALUES (2, 'European Cup', 1, 1, 3, 8, 5000, 6, 0);
    CREATE TABLE EventRestrictions (EventID INTEGER, Value TEXT);
    INSERT INTO EventRestrictions VALUES (2, '008000000401');
    CREATE TABLE List_DigitalGauges (Id INTEGER PRIMARY KEY, Name TEXT);
    CREATE TABLE ChampSeries (Id INTEGER PRIMARY KEY, Name TEXT);
  )SQL");

  shift::catalog::ForzaSqliteCatalog cat;
  std::string err;
  CHECK(cat.open_bytes(fm3_db, "", &err));
  CHECK(cat.schema_info().detected_profile == "fm3");
  CHECK(cat.schema_info().has_digital_gauges && !cat.schema_info().has_event_buckets);
  CHECK(cat.cars().size() == 1 && cat.find_car_by_media("aud_r8v10_10") != nullptr);
  CHECK(cat.find_car(10)->selectable && cat.find_car(10)->drivable);  // sensible default when cols absent
  CHECK(cat.tracks().size() == 1 && cat.find_track(100)->media_name == "LagunaSeca");
  CHECK(cat.events().size() == 1 && cat.events()[0].restrictions.buckets[0].region == 1u);
  CHECK(cat.schema_info().restriction_rows_total == 1 && cat.schema_info().restriction_rows_decoded == 1);

  // In-memory *_merge.slt overlay (ARCH-10): adds a Disc 2 car + track.
  const auto merge_db = build_sqlite_bytes(R"SQL(
    CREATE TABLE Data_Car (Id INTEGER PRIMARY KEY, Year INTEGER, MakeID INTEGER, DisplayName TEXT, MediaName TEXT,
                           ClassID INTEGER, BaseCost INTEGER, PerformanceIndex INTEGER);
    INSERT INTO Data_Car VALUES (20, 2009, 1, 'Zonda R', 'PAG_ZondaR_10', 9, 1700000, 998);
    CREATE TABLE Tracks (id INTEGER PRIMARY KEY, DisplayName TEXT, MediaName TEXT, RibbonIndex INTEGER, Length REAL, Active INTEGER);
    INSERT INTO Tracks VALUES (200, 'Fujimi Kaido', 'FujimiKaido', 0, 16600.0, 1);
  )SQL");
  CHECK(cat.apply_merge_sqlite(merge_db, "disc2_pack30", &err));
  CHECK(cat.cars().size() == 2 && cat.find_car(20) != nullptr);
  CHECK(cat.tracks().size() == 2 && cat.find_track(200) != nullptr);

  // In-memory .sql patch (ARCH-10) + rollback safety on invalid SQL.
  CHECK(cat.apply_sql_patch("UPDATE Data_Car SET PerformanceIndex = 605 WHERE Id = 10;", "patch_sql_1", &err));
  CHECK(cat.find_car(10)->performance_index == 605);
  CHECK(!cat.apply_sql_patch("UPDATE NonExistentTable SET X = 1;", "bad_sql", &err));
  CHECK(cat.find_car(10)->performance_index == 605);  // untouched after rollback
}

int run_corpus() {
  const char* fh1_env = std::getenv("SHIFT_GAME_ROOT");
  const char* fh2_env = std::getenv("SHIFT_FH2_ISO");
  const char* fm3_env = std::getenv("SHIFT_FM3_ROOT");
  if ((!fh1_env || !*fh1_env) && (!fh2_env || !*fh2_env) && (!fm3_env || !*fm3_env)) {
    return 77;  // CTest skip code when no local disc env vars are set
  }

  shift::TitleRegistry reg;
  shift::games::fh1::register_all_builtin_games(reg);

  if (fh1_env && *fh1_env) {
    const fs::path root(fh1_env);
    const auto fp = setup::fingerprint_directory(root);
    std::printf("[corpus] FH1 fingerprint: %s\n", fp.summary.c_str());
    CHECK(fp.valid && fp.title == setup::DetectedTitle::kFh1);
    CHECK(reg.detect_from_directory(root) == reg.find("fh1"));

    shift::vfs::VirtualFileSystem vfs;
    std::string err;
    auto fh1_mod = static_cast<const shift::games::fh1::Fh1GameModule*>(reg.find("fh1"));
    CHECK(fh1_mod->mount_content(vfs, root, nullptr, &err));
    shift::catalog::ForzaSqliteCatalog cat;
    CHECK(cat.load_from_vfs(vfs, fh1_mod->layout(), &err));
    std::printf("[corpus] FH1 catalog: tables=%zu cars=%zu makes=%zu tracks=%zu events=%zu restrictions=%zu/%zu\n",
                cat.schema_info().table_count, cat.cars().size(), cat.makes().size(), cat.tracks().size(),
                cat.events().size(), cat.schema_info().restriction_rows_decoded,
                cat.schema_info().restriction_rows_total);
    CHECK(cat.schema_info().table_count >= 200 && cat.cars().size() >= 150);
    CHECK(cat.schema_info().restriction_rows_decoded == cat.schema_info().restriction_rows_total);
  }

  if (fh2_env && *fh2_env) {
    const fs::path iso_path(fh2_env);
    const auto fp = setup::fingerprint_iso_path(iso_path);
    std::printf("[corpus] FH2 ISO fingerprint: %s\n", fp.summary.c_str());
    CHECK(fp.valid && fp.title == setup::DetectedTitle::kFh2);

    std::string err;
    auto iso = shift::vfs::XisoMount::open(iso_path, &err);
    CHECK(iso != nullptr);
    if (iso) {
      shift::vfs::VirtualFileSystem vfs;
      vfs.mount(iso, shift::vfs::MountLayer::kBaseDisc);
      shift::catalog::ForzaSqliteCatalog cat;
      CHECK(cat.load_from_vfs(vfs, ft360::forza360_layout_fh2(), &err));
      std::printf("[corpus] FH2 catalog: tables=%zu cars=%zu makes=%zu tracks=%zu events=%zu restrictions=%zu/%zu\n",
                  cat.schema_info().table_count, cat.cars().size(), cat.makes().size(), cat.tracks().size(),
                  cat.events().size(), cat.schema_info().restriction_rows_decoded,
                  cat.schema_info().restriction_rows_total);
      CHECK(cat.schema_info().table_count >= 250 && cat.cars().size() >= 200);
      CHECK(cat.schema_info().has_road_trips && cat.schema_info().has_perks);
    }
  }

  if (fm3_env && *fm3_env) {
    const fs::path root(fm3_env);
    const auto fp = setup::fingerprint_directory(root);
    std::printf("[corpus] FM3 fingerprint: %s\n", fp.summary.c_str());
    CHECK(fp.valid && fp.title == setup::DetectedTitle::kFm3Disc1);
    CHECK(reg.detect_from_directory(root) == reg.find("fm3"));

    std::string err;
    auto dir = shift::vfs::DirectoryMount::open(root, &err);
    CHECK(dir != nullptr);
    if (dir) {
      shift::vfs::VirtualFileSystem vfs;
      vfs.mount(dir, shift::vfs::MountLayer::kBaseDisc);
      shift::catalog::ForzaSqliteCatalog cat;
      CHECK(cat.load_from_vfs(vfs, ft360::forza360_layout_fm3(), &err));
      std::printf("[corpus] FM3 catalog: tables=%zu cars=%zu makes=%zu tracks=%zu events=%zu restrictions=%zu/%zu\n",
                  cat.schema_info().table_count, cat.cars().size(), cat.makes().size(), cat.tracks().size(),
                  cat.events().size(), cat.schema_info().restriction_rows_decoded,
                  cat.schema_info().restriction_rows_total);
      CHECK(cat.schema_info().table_count >= 170 && cat.cars().size() >= 300);
      CHECK(cat.schema_info().has_digital_gauges);
      CHECK(cat.schema_info().restriction_rows_decoded == cat.schema_info().restriction_rows_total);
    }
  }

  return g_failures ? 1 : 0;
}

}  // namespace

int main(int argc, char** argv) {
  for (int i = 1; i < argc; ++i) {
    if (std::string_view(argv[i]) == "--corpus") {
      return run_corpus();
    }
  }
  test_core_and_registry();
  test_vfs_layout_and_codecs();
  test_setup_fingerprinting();
  test_catalog_and_parameterized_restrictions();
  if (g_failures) {
    std::fprintf(stderr, "multi_game_arch_tests: %d failure(s)\n", g_failures);
    return 1;
  }
  std::printf("multi_game_arch_tests: all synthetic checks passed\n");
  return 0;
}
