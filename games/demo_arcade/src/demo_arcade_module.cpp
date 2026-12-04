#include "games/demo_arcade/demo_arcade_module.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

namespace shift::games::demo_arcade {
namespace {

constexpr double kTwoPi = 6.283185307179586476925286766559;

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

// Tiny zero-dependency JSON field extractor for synthetic arcade catalog fixtures.
std::string extract_json_str(std::string_view obj, std::string_view key) {
  const std::string pat = "\"" + std::string(key) + "\"";
  const size_t k = obj.find(pat);
  if (k == std::string_view::npos) return {};
  const size_t colon = obj.find(':', k + pat.size());
  if (colon == std::string_view::npos) return {};
  const size_t q0 = obj.find('"', colon + 1);
  if (q0 == std::string_view::npos) return {};
  const size_t q1 = obj.find('"', q0 + 1);
  if (q1 == std::string_view::npos) return {};
  return std::string(obj.substr(q0 + 1, q1 - q0 - 1));
}

double extract_json_num(std::string_view obj, std::string_view key, double def = 0.0) {
  const std::string pat = "\"" + std::string(key) + "\"";
  const size_t k = obj.find(pat);
  if (k == std::string_view::npos) return def;
  const size_t colon = obj.find(':', k + pat.size());
  if (colon == std::string_view::npos) return def;
  size_t p = colon + 1;
  while (p < obj.size() && (obj[p] == ' ' || obj[p] == '\t')) ++p;
  if (p >= obj.size()) return def;
  return std::strtod(std::string(obj.substr(p, 24)).c_str(), nullptr);
}

constexpr std::string_view kBuiltinJson = R"({
  "makes": [
    {"id": 1, "name": "Apex Motors"},
    {"id": 2, "name": "Vortex Works"}
  ],
  "cars": [
    {"id": 101, "make_id": 1, "media": "apex_gt_turbo", "name": "Apex GT Turbo", "year": 2026, "weight": 1180.0, "pi": 780},
    {"id": 102, "make_id": 1, "media": "apex_drift_rs", "name": "Apex Drift RS", "year": 2025, "weight": 1240.0, "pi": 720},
    {"id": 201, "make_id": 2, "media": "vortex_proto_x", "name": "Vortex Proto-X", "year": 2026, "weight": 980.0, "pi": 910},
    {"id": 202, "make_id": 2, "media": "vortex_rally_4", "name": "Vortex Rally-4", "year": 2024, "weight": 1290.0, "pi": 760}
  ],
  "tracks": [
    {"id": 1, "name": "Neon Oval Speedway", "length_m": 820.0},
    {"id": 2, "name": "Skyline Ridge Sprint", "length_m": 2400.0}
  ],
  "events": [
    {"id": 1, "name": "Turbo Boost Cup", "track_id": 1, "laps": 3},
    {"id": 2, "name": "Drift Chain Challenge", "track_id": 1, "laps": 2},
    {"id": 3, "name": "Midnight Time Attack", "track_id": 2, "laps": 1}
  ]
})";

}  // namespace

bool DemoArcadeJsonCatalog::load_from_json(std::string_view json_text, std::string* error) {
  makes_.clear();
  cars_.clear();
  tracks_.clear();
  events_.clear();
  schema_ = shift::catalog::CatalogSchemaInfo{};
  schema_.detected_profile = "demo_arcade_json";

  auto parse_array_objects = [&](std::string_view arr_key, auto&& on_obj) {
    const std::string pat = "\"" + std::string(arr_key) + "\"";
    const size_t k = json_text.find(pat);
    if (k == std::string_view::npos) return;
    const size_t lb = json_text.find('[', k);
    const size_t rb = json_text.find(']', lb == std::string_view::npos ? k : lb);
    if (lb == std::string_view::npos || rb == std::string_view::npos) return;
    size_t pos = lb + 1;
    while (pos < rb) {
      const size_t ob = json_text.find('{', pos);
      if (ob == std::string_view::npos || ob >= rb) break;
      const size_t oe = json_text.find('}', ob);
      if (oe == std::string_view::npos || oe >= rb) break;
      on_obj(json_text.substr(ob, oe - ob + 1));
      pos = oe + 1;
    }
  };

  parse_array_objects("makes", [&](std::string_view obj) {
    shift::catalog::CatalogMake m{};
    m.id = static_cast<int64_t>(extract_json_num(obj, "id"));
    m.display_name = extract_json_str(obj, "name");
    if (m.id > 0) makes_.push_back(std::move(m));
  });
  parse_array_objects("cars", [&](std::string_view obj) {
    shift::catalog::CatalogCar c{};
    c.id = static_cast<int64_t>(extract_json_num(obj, "id"));
    c.make_id = static_cast<int64_t>(extract_json_num(obj, "make_id"));
    c.media_name = extract_json_str(obj, "media");
    c.display_name = extract_json_str(obj, "name");
    c.year = static_cast<int32_t>(extract_json_num(obj, "year", 2026));
    c.curb_weight = extract_json_num(obj, "weight", 1200.0);
    c.performance_index = static_cast<int32_t>(extract_json_num(obj, "pi", 700));
    if (c.id > 0 && !c.media_name.empty()) cars_.push_back(std::move(c));
  });
  parse_array_objects("tracks", [&](std::string_view obj) {
    shift::catalog::CatalogTrack t{};
    t.id = static_cast<int64_t>(extract_json_num(obj, "id"));
    t.display_name = extract_json_str(obj, "name");
    t.media_name = lower_ascii(t.display_name);
    t.length_meters = extract_json_num(obj, "length_m", 1000.0);
    if (t.id > 0) tracks_.push_back(std::move(t));
  });
  parse_array_objects("events", [&](std::string_view obj) {
    shift::catalog::CatalogEvent e{};
    e.id = static_cast<int64_t>(extract_json_num(obj, "id"));
    e.name = extract_json_str(obj, "name");
    e.number_of_races = static_cast<int32_t>(extract_json_num(obj, "laps", 3));
    if (e.id > 0) events_.push_back(std::move(e));
  });

  if (cars_.empty()) {
    if (error) *error = "demo_arcade JSON catalog contained no cars";
    return false;
  }
  schema_.table_count = 4;
  return true;
}

bool DemoArcadeJsonCatalog::load_builtin_defaults() { return load_from_json(kBuiltinJson, nullptr); }

const shift::catalog::CatalogCar* DemoArcadeJsonCatalog::find_car(int64_t id) const {
  for (const auto& c : cars_) {
    if (c.id == id) return &c;
  }
  return nullptr;
}

const shift::catalog::CatalogCar* DemoArcadeJsonCatalog::find_car_by_media(std::string_view media_name) const {
  const std::string want = lower_ascii(media_name);
  for (const auto& c : cars_) {
    if (lower_ascii(c.media_name) == want) return &c;
  }
  return nullptr;
}

const shift::catalog::CatalogMake* DemoArcadeJsonCatalog::find_make(int64_t id) const {
  for (const auto& m : makes_) {
    if (m.id == id) return &m;
  }
  return nullptr;
}

const shift::catalog::CatalogTrack* DemoArcadeJsonCatalog::find_track(int64_t id) const {
  for (const auto& t : tracks_) {
    if (t.id == id) return &t;
  }
  return nullptr;
}

// ---------------------------------------------------------------------------
// DemoArcadeWorldBackend (Procedural Track + BVH8 Collision, ZERO ForzaTech)
// ---------------------------------------------------------------------------
bool DemoArcadeWorldBackend::build_procedural_oval(double radius_x_m, double radius_z_m, double track_width_m,
                                                   int segments) {
  segments = std::clamp(segments, 24, 512);
  scenery_.clear();
  manifest_ = world::WorldManifest{};
  manifest_.game_id = "demo_arcade";
  manifest_.world_name = "neon_oval";
  manifest_.ribbon_name = "oval_00";
  manifest_.kind = world::WorldKind::kCircuit;

  race::AiLineFile ai{};
  ai.version = 1;
  ai.closed = true;
  ai.points.reserve(size_t(segments));

  fh1::FizTile tile{};
  const float half_w = float(track_width_m * 0.5);
  tile.vertices.reserve(size_t(segments) * 2u);

  for (int i = 0; i < segments; ++i) {
    const double th = kTwoPi * double(i) / double(segments);
    const double cx = radius_x_m * std::cos(th);
    const double cz = radius_z_m * std::sin(th);
    const double tx = -radius_x_m * std::sin(th);
    const double tz = radius_z_m * std::cos(th);
    const double tlen = std::max(1e-6, std::hypot(tx, tz));
    const double nx = -tz / tlen;
    const double nz = tx / tlen;

    race::AiLinePoint pt{};
    pt.x = float(cx);
    pt.y = 0.0f;
    pt.z = float(cz);
    pt.lx = float(nx * half_w);
    pt.ly = 0.0f;
    pt.lz = float(nz * half_w);
    pt.offset = 0.0f;
    ai.points.push_back(pt);

    // Outer & inner road edges for collision + visual asphalt ribbon.
    tile.vertices.push_back({float(cx - nx * half_w), 0.0f, float(cz - nz * half_w)});
    tile.vertices.push_back({float(cx + nx * half_w), 0.0f, float(cz + nz * half_w)});
  }

  for (int i = 0; i < segments; ++i) {
    const uint32_t i0 = uint32_t(i * 2);
    const uint32_t i1 = uint32_t(i * 2 + 1);
    const uint32_t j0 = uint32_t(((i + 1) % segments) * 2);
    const uint32_t j1 = uint32_t(((i + 1) % segments) * 2 + 1);
    fh1::FizTriangle t0{};
    t0.v = {i0, i1, j1};
    t0.normal = {0.0f, 1.0f, 0.0f};
    fh1::FizTriangle t1{};
    t1.v = {i0, j1, j0};
    t1.normal = {0.0f, 1.0f, 0.0f};
    tile.triangles.push_back(t0);
    tile.triangles.push_back(t1);

    const std::array<float, 3> col = (i % 2 == 0) ? std::array<float, 3>{0.22f, 0.24f, 0.28f}
                                                  : std::array<float, 3>{0.20f, 0.22f, 0.26f};
    scenery_.push_back(world::WorldTriangle{tile.vertices[i0], tile.vertices[i1], tile.vertices[j1], {0, 1, 0}, col, 0});
    scenery_.push_back(world::WorldTriangle{tile.vertices[i0], tile.vertices[j1], tile.vertices[j0], {0, 1, 0}, col, 0});
  }

  collision_.build_from_tiles({tile});
  line_provider_ = std::make_unique<race::OwtRacingLineProvider>(std::move(ai));

  bounds_.min_pt = {float(-radius_x_m - half_w), -5.0f, float(-radius_z_m - half_w)};
  bounds_.max_pt = {float(radius_x_m + half_w), 25.0f, float(radius_z_m + half_w)};
  bounds_.valid = true;

  manifest_.default_spawn = {float(radius_x_m), 0.2f, 0.0f};
  manifest_.default_heading_rad = 0.0f;

  lighting_.parsed = true;
  lighting_.ambient_rgb = {0.35f, 0.40f, 0.50f};
  lighting_.sh_top_rgb = {0.42f, 0.65f, 0.98f};
  lighting_.sh_bottom_rgb = {0.20f, 0.22f, 0.26f};
  loaded_ = true;
  return true;
}

std::string DemoArcadeWorldBackend::summary() const {
  char buf[160];
  std::snprintf(buf, sizeof(buf), "DemoArcade(procedural_oval): tris=%zu lap=%.1fm", scenery_.size(),
                line_provider_ ? line_provider_->lap_length_m() : 0.0);
  return std::string(buf);
}

// ---------------------------------------------------------------------------
// DemoArcadeGameModule
// ---------------------------------------------------------------------------
DemoArcadeGameModule::DemoArcadeGameModule() {
  desc_.id = "demo_arcade";
  desc_.display_name = "Shift Arcade Demo (Synthetic Non-Forza)";
  desc_.short_name = "ARC";
  desc_.platform_era = "thirdparty";
  desc_.title_id = 0;
  desc_.format_family = shift::FormatFamilyKind::kThirdParty;
  desc_.world_mode = shift::WorldMode::kCircuit;
  desc_.lighting_model = shift::LightingModel::kBakedTrack;
  desc_.ui_runtime = shift::UiRuntimeKind::kCustomRetained;
  desc_.audio_backend = shift::AudioBackendKind::kCustomPcm;
  desc_.video_codec = shift::VideoCodecKind::kGenericFfmpeg;
  desc_.physics_profile = shift::PhysicsProfileKind::kArcadeSimcade;
  desc_.capabilities.has_circuit_tracks = true;
  desc_.capabilities.has_boost_nitrous = true;
  desc_.capabilities.has_drift_scoring = true;
  desc_.capabilities.has_pit_stops = false;
  desc_.capabilities.has_multi_disc = false;
  desc_.capabilities.max_grid_cars = 8;
  desc_.capabilities.physics_substep_hz = 240;
  desc_.content.db_rel_path = "catalog.json";
  desc_.content.default_world = "neon_oval";
}

shift::WorldSpawn DemoArcadeGameModule::default_spawn() const {
  return shift::WorldSpawn{"neon_oval_start", "Neon Oval Start/Finish", 160.0, 0.2, 0.0, 0.0, 0};
}

std::vector<shift::WorldSpawn> DemoArcadeGameModule::named_spawns() const { return {default_spawn()}; }

void register_demo_arcade_module(shift::TitleRegistry& registry) {
  registry.register_module(std::make_unique<DemoArcadeGameModule>());
}

}  // namespace shift::games::demo_arcade
