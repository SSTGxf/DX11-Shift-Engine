#include "shift/title_registry.h"

#include <algorithm>
#include <cctype>

namespace shift {
namespace fs = std::filesystem;

namespace {

bool eq_ci(std::string_view a, std::string_view b) {
  if (a.size() != b.size()) return false;
  for (size_t i = 0; i < a.size(); ++i) {
    if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) {
      return false;
    }
  }
  return true;
}

fs::path find_ci_child(const fs::path& dir, std::string_view name) {
  std::error_code ec;
  if (!fs::is_directory(dir, ec)) return {};
  const fs::path direct = dir / name;
  if (fs::exists(direct, ec)) return direct;
  for (const auto& entry : fs::directory_iterator(dir, ec)) {
    if (eq_ci(entry.path().filename().string(), name)) return entry.path();
  }
  return {};
}

bool path_exists_ci(const fs::path& root, std::string_view rel) {
  fs::path cur = root;
  size_t pos = 0;
  while (pos < rel.size()) {
    size_t next = rel.find_first_of("/\\", pos);
    std::string_view part = (next == std::string_view::npos) ? rel.substr(pos) : rel.substr(pos, next - pos);
    pos = (next == std::string_view::npos) ? rel.size() : next + 1;
    if (part.empty() || part == ".") continue;
    cur = find_ci_child(cur, part);
    if (cur.empty()) return false;
  }
  return !cur.empty();
}

}  // namespace

std::string normalize_game_id(std::string_view raw) {
  size_t b = 0;
  while (b < raw.size() && std::isspace(static_cast<unsigned char>(raw[b]))) ++b;
  size_t e = raw.size();
  while (e > b && std::isspace(static_cast<unsigned char>(raw[e - 1]))) --e;
  std::string out;
  out.reserve(e - b);
  for (size_t i = b; i < e; ++i) {
    out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(raw[i]))));
  }
  return out;
}

bool TitleRegistry::register_module(std::unique_ptr<IGameModule> module) {
  if (!module) return false;
  const std::string key = normalize_game_id(module->descriptor().id);
  if (key.empty()) return false;
  for (auto& existing : modules_) {
    if (eq_ci(existing->descriptor().id, key)) {
      existing = std::move(module);
      return true;
    }
  }
  modules_.push_back(std::move(module));
  return true;
}

const IGameModule* TitleRegistry::find(std::string_view id_or_alias) const {
  const std::string needle = normalize_game_id(id_or_alias);
  if (needle.empty()) return nullptr;
  for (const auto& m : modules_) {
    const auto& d = m->descriptor();
    if (eq_ci(d.id, needle)) return m.get();
    for (const auto& alias : d.aliases) {
      if (eq_ci(alias, needle)) return m.get();
    }
  }
  return nullptr;
}

const IGameModule* TitleRegistry::find_by_title_id(uint32_t title_id) const {
  if (title_id == 0) return nullptr;
  for (const auto& m : modules_) {
    if (m->descriptor().title_id == title_id) return m.get();
  }
  return nullptr;
}

const IGameModule* TitleRegistry::detect_from_directory(const fs::path& game_root) const {
  std::error_code ec;
  if (game_root.empty() || !fs::exists(game_root, ec)) return nullptr;
  for (const auto& m : modules_) {
    if (m->matches_directory(game_root)) return m.get();
  }
  return nullptr;
}

std::vector<const IGameModule*> TitleRegistry::all() const {
  std::vector<const IGameModule*> out;
  out.reserve(modules_.size());
  for (const auto& m : modules_) out.push_back(m.get());
  std::sort(out.begin(), out.end(),
            [](const IGameModule* a, const IGameModule* b) { return a->descriptor().id < b->descriptor().id; });
  return out;
}

std::vector<std::string> TitleRegistry::ids() const {
  std::vector<std::string> out;
  for (const IGameModule* m : all()) out.push_back(m->descriptor().id);
  return out;
}

DescriptorGameModule::DescriptorGameModule(GameDescriptor desc, std::string default_car, WorldSpawn spawn)
    : desc_(std::move(desc)), default_car_(std::move(default_car)), spawn_(std::move(spawn)) {}

bool DescriptorGameModule::matches_directory(const fs::path& game_root) const {
  std::error_code ec;
  if (game_root.empty() || !fs::is_directory(game_root, ec)) return false;
  const fs::path media = eq_ci(game_root.filename().string(), "media") ? game_root : find_ci_child(game_root, "media");
  if (media.empty()) return false;

  if (!desc_.content.default_world.empty()) {
    if (path_exists_ci(media, "tracks/" + desc_.content.default_world)) return true;
  }
  if (desc_.id == "fm3") {
    return path_exists_ci(media, "DigitalGauges") && path_exists_ci(media, "Tracks/AmalfiGP");
  }
  if (desc_.id == "fm4") {
    return path_exists_ci(media, "Tracks/BerneseAlps") || path_exists_ci(media, "Tracks/TopGear");
  }
  return false;
}

TitleRegistry& default_title_registry() {
  static TitleRegistry registry;
  return registry;
}

void register_builtin_forza360_descriptors(TitleRegistry& registry) {
  if (!registry.find("fh2")) {
    registry.register_module(std::make_unique<DescriptorGameModule>(make_fh2_descriptor(), "LAM_Huracan_14"));
  }
  if (!registry.find("fm3")) {
    registry.register_module(std::make_unique<DescriptorGameModule>(make_fm3_descriptor(), "AUD_R8V10_10"));
  }
  if (!registry.find("fm4")) {
    registry.register_module(std::make_unique<DescriptorGameModule>(make_fm4_descriptor(), "FER_458Italia_10"));
  }
}

}  // namespace shift
