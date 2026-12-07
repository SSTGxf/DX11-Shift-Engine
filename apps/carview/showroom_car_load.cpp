#include "showroom_internal.h"

#include "cars/bake.h"
#include "cars/database.h"
#include "cars/mods.h"
#include "cars/sources.h"
#include "cars/texture_mods.h"
#include "fh1data/xds.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <list>
#include <mutex>
#include <regex>
#include <set>
#include <unordered_map>
#include <unordered_set>

namespace carview {

namespace {

// Thread-safe shared in-memory disc car/wheel/tyre/shared cache for zero-bake
// direct-from-disc loading. Decodes Shared.zip and TireA/TireC once per session
// and caches recently decoded wheels and cars in bounded LRUs so car swaps,
// traffic spawning, and race opponent loading are fast and parallel-safe.
class DiscCarCache {
 public:
  static DiscCarCache& instance() {
    static DiscCarCache cache;
    return cache;
  }

  void set_root(const std::filesystem::path& game_root, const std::filesystem::path& state_root) {
    std::lock_guard<std::mutex> lock(mu_);
    if (game_root_ == game_root && state_root_ == state_root) return;
    game_root_ = game_root;
    state_root_ = state_root;
    reset_locked();
  }

  std::filesystem::path configured_game_root() const {
    std::lock_guard<std::mutex> lock(mu_);
    return game_root_;
  }

  bool discover_cars(const std::filesystem::path& game_root, const std::filesystem::path& state_root,
                     std::map<int64_t, std::string>& out_ids, std::vector<std::string>& out_media,
                     std::string* error) {
    std::lock_guard<std::mutex> lock(mu_);
    if (!ensure_init_locked(game_root, state_root, error)) return false;
    out_ids.clear();
    out_media.clear();
    std::set<std::string> media_set;
    for (const auto& [key, row] : chosen_) {
      if (!install_.find_car(row->media_name)) continue;
      media_set.insert(key);
      for (const cars::CarRow* r : all_rows_[key]) {
        out_ids[r->id] = r->media_name;
      }
    }
    out_media.assign(media_set.begin(), media_set.end());
    return !out_media.empty();
  }

  bool load_car(const std::filesystem::path& game_root, const std::string& car_name, int64_t car_id,
                cars::bake::Bake& out, std::string* error) {
    const std::string key = lower(car_name);
    const std::string cache_key = (car_id != 0) ? (key + "#" + std::to_string(car_id)) : key;
    cars::FolderRef ref;
    cars::CarRow chosen_row;
    std::vector<cars::bake::StockRow> stock_rows;
    std::string own_tyre;
    {
      std::lock_guard<std::mutex> lock(mu_);
      if (!ensure_init_locked(game_root, state_root_, error)) return false;
      if (auto hit = lru_get(car_lru_, car_lru_map_, cache_key)) {
        out = *hit;
        return true;
      }
      const cars::CarRow* primary = nullptr;
      if (car_id != 0) {
        if (auto ait = all_rows_.find(key); ait != all_rows_.end()) {
          for (const cars::CarRow* r : ait->second) {
            if (r && r->id == car_id) {
              primary = r;
              break;
            }
          }
        }
      }
      if (!primary) {
        auto it = chosen_.find(key);
        if (it == chosen_.end() || !it->second) {
          if (error) *error = "car '" + car_name + "' not found in game database";
          return false;
        }
        primary = it->second;
      }
      auto found = install_.find_car(primary->media_name);
      if (!found) {
        if (error) *error = "car folder '" + primary->media_name + "' not found on disc";
        return false;
      }
      ref = *found;
      chosen_row = *primary;
      // Match apps/carbake/main.cpp 1:1: requested/baked row first, then all other Data_Car rows sharing this model.
      stock_rows.push_back({primary->id, primary->stock_parts, primary->removed_parts, primary->race_livery,
                            primary->has_stock_body});
      if (auto ait = all_rows_.find(key); ait != all_rows_.end()) {
        for (const cars::CarRow* r : ait->second) {
          if (r != primary) {
            stock_rows.push_back({r->id, r->stock_parts, r->removed_parts, r->race_livery, r->has_stock_body});
          }
        }
      }
      const std::string candidate_tyre = std::string(cars::kTyreTextures) + key;
      if (install_.find_wheel(candidate_tyre)) own_tyre = candidate_tyre;
    }

    auto decoded = std::make_shared<cars::bake::Bake>();
    std::string err;
    if (!cars::bake_car(ref, chosen_row, *decoded, &err)) {
      if (error) *error = err;
      return false;
    }
    if (!own_tyre.empty()) {
      decoded->car.tyre_media = own_tyre;
      decoded->car.tyre_texture_media = own_tyre;
    }
    decoded->car.stock_rows = std::move(stock_rows);

    {
      std::lock_guard<std::mutex> lock(mu_);
      lru_put(car_lru_, car_lru_map_, cache_key, decoded, kMaxCachedCars);
    }
    out = *decoded;
    return true;
  }

  bool load_wheel(const std::filesystem::path& game_root, const std::string& wheel_media, bool tyre,
                  cars::bake::Bake& out, std::string* error) {
    const std::string key = lower(wheel_media);
    const std::string cache_key = (tyre ? "t:" : "w:") + key;
    cars::FolderRef ref;
    bool have_ref = false;
    std::filesystem::path eff_root;
    {
      std::lock_guard<std::mutex> lock(mu_);
      if (ensure_init_locked(game_root, state_root_, nullptr)) {
        if (auto hit = lru_get(wheel_lru_, wheel_lru_map_, cache_key)) {
          out = *hit;
          return true;
        }
        if (auto found = install_.find_wheel(key)) {
          ref = *found;
          have_ref = true;
        }
      }
      eff_root = !game_root.empty() ? game_root : game_root_;
    }

    auto decoded = std::make_shared<cars::bake::Bake>();
    std::string err;
    bool ok = false;
    if (have_ref) {
      ok = cars::bake_wheel(ref, tyre, *decoded, &err);
    } else if (!eff_root.empty()) {
      ok = cars::load_wheel_from_disc(eff_root, wheel_media, tyre, *decoded, &err);
    } else {
      err = "no game root for wheel " + wheel_media;
    }
    if (!ok) {
      if (error) *error = err;
      return false;
    }

    {
      std::lock_guard<std::mutex> lock(mu_);
      lru_put(wheel_lru_, wheel_lru_map_, cache_key, decoded, kMaxCachedWheels);
    }
    out = *decoded;
    return true;
  }

  bool load_shared(const std::filesystem::path& game_root, cars::bake::Bake& out, std::string* error) {
    cars::FolderRef ref;
    {
      std::lock_guard<std::mutex> lock(mu_);
      if (!ensure_init_locked(game_root, state_root_, error)) return false;
      if (shared_bake_) {
        out = *shared_bake_;
        return true;
      }
      auto it = install_.base_cars.find("shared");
      if (it == install_.base_cars.end()) {
        if (error) *error = "no media/cars/Shared.zip on disc";
        return false;
      }
      ref = it->second;
    }

    auto decoded = std::make_shared<cars::bake::Bake>();
    std::string err;
    if (!cars::bake_shared(ref, *decoded, &err)) {
      if (error) *error = err;
      return false;
    }

    {
      std::lock_guard<std::mutex> lock(mu_);
      if (!shared_bake_) shared_bake_ = decoded;
      out = *shared_bake_;
    }
    return true;
  }

  bool find_car_ref(const std::filesystem::path& game_root, const std::string& car_name,
                    cars::FolderRef& out) {
    std::lock_guard<std::mutex> lock(mu_);
    if (!ensure_init_locked(game_root, state_root_, nullptr)) return false;
    auto ref = install_.find_car(car_name);
    if (!ref) return false;
    out = *ref;
    return true;
  }

 private:
#ifdef __ANDROID__
  // Android unified RAM: keep only the active car + immediate wheel cache on CPU.
  static constexpr size_t kMaxCachedCars = 2;
  static constexpr size_t kMaxCachedWheels = 4;
#else
  static constexpr size_t kMaxCachedCars = 32;
  static constexpr size_t kMaxCachedWheels = 32;
#endif

  using LruList = std::list<std::pair<std::string, std::shared_ptr<const cars::bake::Bake>>>;
  using LruMap = std::unordered_map<std::string, LruList::iterator>;

  static std::shared_ptr<const cars::bake::Bake> lru_get(LruList& lru, LruMap& map, const std::string& key) {
    auto it = map.find(key);
    if (it == map.end()) return nullptr;
    lru.splice(lru.begin(), lru, it->second);
    return it->second->second;
  }

  static void lru_put(LruList& lru, LruMap& map, const std::string& key,
                      std::shared_ptr<const cars::bake::Bake> val, size_t max_entries) {
    auto it = map.find(key);
    if (it != map.end()) {
      it->second->second = std::move(val);
      lru.splice(lru.begin(), lru, it->second);
      return;
    }
    lru.emplace_front(key, std::move(val));
    map[key] = lru.begin();
    while (lru.size() > max_entries) {
      map.erase(lru.back().first);
      lru.pop_back();
    }
  }

  void reset_locked() {
    initialized_ = false;
    install_ = {};
    db_ = {};
    chosen_.clear();
    all_rows_.clear();
    shared_bake_.reset();
    wheel_lru_.clear();
    wheel_lru_map_.clear();
    car_lru_.clear();
    car_lru_map_.clear();
  }

  bool ensure_init_locked(const std::filesystem::path& req_game, const std::filesystem::path& req_state,
                          std::string* error) {
    const std::filesystem::path eff_game = !req_game.empty() ? req_game : game_root_;
    const std::filesystem::path eff_state = !req_state.empty() ? req_state : state_root_;
    if (eff_game.empty()) {
      if (error) *error = "no game root configured for direct-from-disc loading";
      return false;
    }
    if (initialized_ && game_root_ == eff_game && state_root_ == eff_state) return true;
    reset_locked();
    game_root_ = eff_game;
    state_root_ = eff_state;
    std::string err;
    if (!cars::discover_install(game_root_, state_root_, "", install_, &err) ||
        !cars::load_database(install_, db_, &err)) {
      if (error) *error = err;
      return false;
    }
    // One primary row per distinct media name: selectable first, then lowest Id (matches carbake).
    for (const auto& r : db_.cars) {
      const std::string key = cars::lower(r.media_name);
      auto& slot = chosen_[key];
      if (!slot || (r.selectable && !slot->selectable)) slot = &r;
      all_rows_[key].push_back(&r);
    }
    initialized_ = true;
    return true;
  }

  mutable std::mutex mu_;
  std::filesystem::path game_root_;
  std::filesystem::path state_root_;
  bool initialized_ = false;
  cars::Install install_;
  cars::Database db_;
  std::map<std::string, const cars::CarRow*> chosen_;
  std::map<std::string, std::vector<const cars::CarRow*>> all_rows_;
  std::shared_ptr<const cars::bake::Bake> shared_bake_;
  LruList wheel_lru_;
  LruMap wheel_lru_map_;
  LruList car_lru_;
  LruMap car_lru_map_;
};

struct CarAnimEventsFlags {
  bool has_rear_wing = false;
  bool has_headlight = false;
  bool has_engine_vent = false;
};

CarAnimEventsFlags parse_car_anim_events_xml(const std::string& xml) {
  CarAnimEventsFlags out;
  const std::string lx = lower(xml);
  size_t pos = 0;
  while ((pos = lx.find('<', pos)) != std::string::npos) {
    const size_t end = lx.find('>', pos + 1);
    if (end == std::string::npos) break;
    const std::string tag = lx.substr(pos + 1, end - pos - 1);
    pos = end + 1;
    if (tag.rfind("part", 0) != 0 && tag.rfind("physicspart", 0) != 0) continue;
    const size_t np = tag.find("name=\"");
    if (np == std::string::npos) continue;
    const size_t v0 = np + 6;
    const size_t v1 = tag.find('"', v0);
    if (v1 == std::string::npos) continue;
    const std::string name = tag.substr(v0, v1 - v0);
    if (name.find("headlight") != std::string::npos) {
      out.has_headlight = true;
    } else if (name.find("wing") != std::string::npos || name.find("spoiler") != std::string::npos) {
      out.has_rear_wing = true;
    } else if (name.find("vent") != std::string::npos) {
      out.has_engine_vent = true;
    }
  }
  return out;
}

struct ParsedCarAttribs {
  std::array<float, 3> driver_hands_offset{0.0f, 0.0f, 0.0f};
  float driver_hands_scale = 1.0f;
  std::array<float, 3> wheel_pos_offset{0.0f, 0.0f, 0.0f};
  float wheel_rot_offset_deg = 0.0f;
  bool has_wheel_pos = false;
  bool has_wheel_rot = false;
  drive::CockpitGaugeCalibration gauges;
};

ParsedCarAttribs parse_car_attribs_xml(const std::string& xml) {
  ParsedCarAttribs out;
  const std::string lx = lower(xml);

  auto read_attr_f = [](const std::string& tag, const char* key, float& dst) -> bool {
    const std::string k = std::string(key) + "=\"";
    size_t p = 0;
    while ((p = tag.find(k, p)) != std::string::npos) {
      if (p == 0 || std::isspace(static_cast<unsigned char>(tag[p - 1]))) {
        char* stop = nullptr;
        const float v = std::strtof(tag.c_str() + p + k.size(), &stop);
        if (stop != tag.c_str() + p + k.size() && std::isfinite(v)) {
          dst = v;
          return true;
        }
        return false;
      }
      ++p;
    }
    return false;
  };

  auto read_tag_scalar = [&](const char* tag_name, float& dst) -> bool {
    const std::string open = std::string("<") + tag_name;
    size_t p = 0;
    while ((p = lx.find(open, p)) != std::string::npos) {
      const size_t after = p + open.size();
      if (after < lx.size() &&
          (std::isspace(static_cast<unsigned char>(lx[after])) || lx[after] == '/' || lx[after] == '>')) {
        const size_t gt = lx.find('>', after);
        if (gt == std::string::npos) break;
        const std::string attrs = lx.substr(after, gt - after);
        if (read_attr_f(attrs, "value", dst) || read_attr_f(attrs, "val", dst)) return true;
        if (gt > after && lx[gt - 1] != '/') {
          const size_t close = lx.find('<', gt + 1);
          if (close != std::string::npos && close > gt + 1) {
            char* stop = nullptr;
            const std::string body = lx.substr(gt + 1, close - (gt + 1));
            const float v = std::strtof(body.c_str(), &stop);
            if (stop != body.c_str() && std::isfinite(v)) {
              dst = v;
              return true;
            }
          }
        }
      }
      p = after;
    }
    return false;
  };

  auto read_tag_vec3 = [&](const char* tag_name, std::array<float, 3>& dst) -> bool {
    const std::string open = std::string("<") + tag_name;
    size_t p = 0;
    while ((p = lx.find(open, p)) != std::string::npos) {
      const size_t after = p + open.size();
      if (after < lx.size() &&
          (std::isspace(static_cast<unsigned char>(lx[after])) || lx[after] == '/' || lx[after] == '>')) {
        const size_t gt = lx.find('>', after);
        if (gt == std::string::npos) break;
        const std::string attrs = lx.substr(after, gt - after);
        bool got = false;
        got |= read_attr_f(attrs, "x", dst[0]);
        got |= read_attr_f(attrs, "y", dst[1]);
        got |= read_attr_f(attrs, "z", dst[2]);
        if (got) return true;
        const size_t vp = attrs.find("value=\"");
        if (vp != std::string::npos) {
          float vx = 0, vy = 0, vz = 0;
          if (std::sscanf(attrs.c_str() + vp + 7, "%f , %f , %f", &vx, &vy, &vz) == 3 ||
              std::sscanf(attrs.c_str() + vp + 7, "%f %f %f", &vx, &vy, &vz) == 3) {
            dst = {vx, vy, vz};
            return true;
          }
        }
      }
      p = after;
    }
    return false;
  };

  read_tag_vec3("driverhandsoffset", out.driver_hands_offset);
  read_tag_scalar("driverhandsoffsetx", out.driver_hands_offset[0]);
  read_tag_scalar("driverhandsoffsety", out.driver_hands_offset[1]);
  read_tag_scalar("driverhandsoffsetz", out.driver_hands_offset[2]);
  {
    std::array<float, 3> hs{1.0f, 1.0f, 1.0f};
    if (read_tag_scalar("driverhandsscale", out.driver_hands_scale)) {
      out.driver_hands_scale = std::clamp(out.driver_hands_scale, 0.5f, 1.6f);
    } else if (read_tag_vec3("driverhandsscale", hs)) {
      out.driver_hands_scale = std::clamp((hs[0] + hs[1] + hs[2]) / 3.0f, 0.5f, 1.6f);
    }
  }
  out.has_wheel_pos |= read_tag_vec3("cockpitwheelpositionoffset", out.wheel_pos_offset);
  out.has_wheel_pos |= read_tag_scalar("cockpitwheelpositionoffsetx", out.wheel_pos_offset[0]);
  out.has_wheel_pos |= read_tag_scalar("cockpitwheelpositionoffsety", out.wheel_pos_offset[1]);
  out.has_wheel_pos |= read_tag_scalar("cockpitwheelpositionoffsetz", out.wheel_pos_offset[2]);
  out.has_wheel_rot |= read_tag_scalar("cockpitwheelrotationoffset", out.wheel_rot_offset_deg);

  // Parse <Gauges><Speed/Tach/Fuel/Boost/Power> <TickMark> tables (CAR_LAMPS.md §7.2).
  std::string_view gauge_scope = lx;
  if (const size_t g0 = lx.find("<gauges"); g0 != std::string::npos) {
    const size_t g1 = lx.find("</gauges>", g0);
    if (g1 != std::string::npos) gauge_scope = std::string_view(lx).substr(g0, g1 - g0 + 9);
  }
  auto parse_gauge_block = [&](std::initializer_list<const char*> names, drive::GaugeConfig& cfg, bool& has_flag) {
    for (const char* nm : names) {
      const std::string open = std::string("<") + nm;
      const std::string close = std::string("</") + nm + ">";
      size_t p = 0;
      while ((p = gauge_scope.find(open, p)) != std::string_view::npos) {
        const size_t after = p + open.size();
        if (after < gauge_scope.size() &&
            (std::isspace(static_cast<unsigned char>(gauge_scope[after])) || gauge_scope[after] == '>')) {
          const size_t end = gauge_scope.find(close, after);
          if (end == std::string_view::npos) break;
          const std::string_view blk = gauge_scope.substr(p, end - p + close.size());
          if (drive::parse_gauge_tick_marks_xml(blk, cfg)) {
            const size_t gt = blk.find('>');
            const std::string head = gt != std::string_view::npos ? std::string(blk.substr(0, gt)) : std::string();
            float mn = cfg.cal_points.front().second;
            float mx = cfg.cal_points.back().second;
            (void)read_attr_f(head, "min", mn);
            (void)read_attr_f(head, "minval", mn);
            (void)read_attr_f(head, "max", mx);
            (void)read_attr_f(head, "maxval", mx);
            cfg.min_val = mn;
            cfg.max_val = mx;
            has_flag = true;
            return;
          }
          p = end + close.size();
        } else {
          p = after;
        }
      }
    }
  };
  parse_gauge_block({"speed", "speedometer", "speedgauge"}, out.gauges.speed, out.gauges.has_speed);
  parse_gauge_block({"tach", "tachometer", "rpm", "tachgauge"}, out.gauges.tach, out.gauges.has_tach);
  parse_gauge_block({"fuel", "fuelgauge"}, out.gauges.fuel, out.gauges.has_fuel);
  parse_gauge_block({"boost", "boostgauge"}, out.gauges.boost, out.gauges.has_boost);
  parse_gauge_block({"power", "powergauge"}, out.gauges.power, out.gauges.has_power);
  return out;
}

}  // namespace

bool open_disc_car_folder(const std::filesystem::path& game_root, const std::string& car_name,
                          cars::Folder& out) {
  cars::FolderRef ref;
  if (!game_root.empty() && DiscCarCache::instance().find_car_ref(game_root, car_name, ref)) {
    if (out.open(ref, nullptr)) return true;
  }
  if (!game_root.empty() && !car_name.empty()) {
    const std::string car_l = lower(car_name);
    std::filesystem::path zip_path = game_root / "media" / "cars" / (car_l + ".zip");
    if (!std::filesystem::exists(zip_path)) zip_path = game_root / "media" / "cars" / (car_name + ".zip");
    if (std::filesystem::exists(zip_path)) {
      cars::FolderRef fallback;
      fallback.kind = cars::FolderRef::Kind::kArchive;
      fallback.path = zip_path;
      fallback.name = car_name;
      if (out.open(fallback, nullptr)) return true;
    }
  }
  return false;
}

void Showroom::set_disc_root(const std::filesystem::path& game_root, const std::filesystem::path& state_root) {
  DiscCarCache::instance().set_root(game_root, state_root);
}

bool Showroom::discover_disc_cars(const std::filesystem::path& game_root, const std::filesystem::path& state_root,
                                  std::map<int64_t, std::string>& out_ids, std::vector<std::string>& out_media,
                                  std::string* error) {
  return DiscCarCache::instance().discover_cars(game_root, state_root, out_ids, out_media, error);
}

// The model's own name for a sheet, e.g. "tyre:sidewall" with tyre textures
// "tirea" (or a car's own "tireatoy_fjcruiser_12") -> "sidewalla_clr.xds",
// and "tyre:sidewall_nrm" -> "sidewalla_nrm.xds".
std::string tyre_texture_member(const std::string& sheet, const std::string& tyre_media) {
  const char letter = tyre_media.size() > 4 ? tyre_media[4] : 'a';
  if (ends_with(sheet, "_nrm")) return sheet.substr(0, sheet.size() - 4) + letter + "_nrm.xds";
  return sheet + letter + "_clr.xds";
}

// Upgrade parts ("bumperFrace", "wingrace", "cagerace") are not drawn, and
// of a variant set ("bumperFa".."bumperFd") only the first real one, where
// `real` holds the lower-case names of parts that are not stand-ins (spec
// question Q4).
bool hidden_variant(const std::string& name, const std::set<std::string>& real) {
  const std::string n = lower(name);
  if (ends_with(n, "race")) return true;
  if (n.size() > 1) {
    const char last = n.back();
    if (last >= 'b' && last <= 'h') {
      const std::string stem = n.substr(0, n.size() - 1);
      for (char c = 'a'; c < last; ++c)
        if (real.count(stem + c)) return true;
    }
  }
  return false;
}

// FORMAT-CARS, Stock parts: the upgrade-family member a part name is or
// extends ("winga_arm1" follows "winga"), or "" when it is in no family
// (bumpers, skirts, hood and wing by letter or race, the race hoods, the
// roll cage, and the exhausts, which no table names).
std::string family_member(const std::string& name) {
  const std::string n = lower(name);
  const size_t us = n.find('_');
  const std::string base = (us == std::string::npos) ? n : n.substr(0, us);
  if (base.empty()) return {};
  if (base == "cagerace" || base == "hoodpsrace" || base == "hoodcirace") return base;
  // exhaust[lr]?[a-z]
  if (base.rfind("exhaust", 0) == 0) {
    const size_t rem = base.size() - 7;
    if (rem == 1 && base[7] >= 'a' && base[7] <= 'z') return base;
    if (rem == 2 && (base[7] == 'l' || base[7] == 'r') && base[8] >= 'a' && base[8] <= 'z') return base;
  }
  // (glass|lexan)[a-z0-9]*b
  if ((base.rfind("glass", 0) == 0 || base.rfind("lexan", 0) == 0) && base.back() == 'b') {
    const size_t pref = 5;
    bool ok = true;
    for (size_t i = pref; i + 1 < base.size(); ++i) {
      const char c = base[i];
      if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) {
        ok = false;
        break;
      }
    }
    if (ok) return base;
  }
  // CAR-13: Restrict upgrade families strictly to the 8 List_PartsStrings families
  // (bumperF, bumperR, hood, skirt, wing, spoiler, rollcage, fender + bumperframe/wing subparts)
  // so non-upgrade lettered parts (mirrorRa, trunk*, grille*, wing1..3*) are never hidden.
  static constexpr std::string_view kPrefixes[] = {
      "bumperframef", "bumperframer", "bumperf", "bumperr", "skirtl",  "skirtr",
      "wingcenter",   "wingendl",     "wingendr", "wing",   "spoiler", "hood",
      "rollcage",     "fender",
  };
  for (std::string_view p : kPrefixes) {
    if (base.size() <= p.size() || base.compare(0, p.size(), p) != 0) continue;
    const std::string_view suf(base.data() + p.size(), base.size() - p.size());
    if ((suf.size() == 1 && suf[0] >= 'a' && suf[0] <= 'z') || suf == "race") return base;
  }
  return {};
}

// Whether a family member is drawn for a stock row: exhausts by letter a,
// the rest when a stock row names it.
bool stock_hidden(const std::string& member, const cars::bake::StockRow& stock) {
  if (member.rfind("exhaust", 0) == 0) {
    const size_t rem = member.size() - 7;
    if (rem == 1 && member[7] >= 'a' && member[7] <= 'z') return member[7] != 'a';
    if (rem == 2 && (member[7] == 'l' || member[7] == 'r') && member[8] >= 'a' && member[8] <= 'z')
      return member[8] != 'a';
  }
  return !std::binary_search(stock.parts.begin(), stock.parts.end(), member);
}

// Some LOD0, cockpit, brake and rim models hold stand-ins instead of
// geometry: a cube of exactly 17 vertices (0 to 0.2 m across; 506 such
// pools over the 240 cars and their wheels, while every real 17-vertex pool
// is a flat pane), a quad or triangle pair of at most 6 vertices, or a box
// of at most 24 vertices all on its bounding box's corners (one car's whole
// LOD0 body). Such pools are not drawn.
bool stub_pool(const std::vector<bake::Vertex>& pool) {
  if (pool.size() <= 6) return true;
  if (pool.size() > 24) return false;
  std::array<float, 3> lo = pool[0].position, hi = lo;
  for (const auto& v : pool)
    for (size_t k = 0; k < 3; ++k) {
      lo[k] = std::min(lo[k], v.position[k]);
      hi[k] = std::max(hi[k], v.position[k]);
    }
  const float x = hi[0] - lo[0], y = hi[1] - lo[1], z = hi[2] - lo[2];
  if (pool.size() == 17 && std::max({x, y, z}) - std::min({x, y, z}) <= 0.02f) return true;
  for (const auto& v : pool)
    for (size_t k = 0; k < 3; ++k)
      if (std::fabs(v.position[k] - lo[k]) > 0.001f && std::fabs(v.position[k] - hi[k]) > 0.001f) return false;
  return true;
}

// The part's best drawable LOD: the lowest whose pool is not a stand-in,
// or -1. When min_lod > 0, picks the lowest lod >= min_lod (falling back to
// highest available lod >= 1 before LOD0).
int32_t best_lod(const bake::Part& part, int32_t min_lod) {
  std::set<int32_t> lods;
  for (const auto& s : part.subsections)
    if ((s.material != MaterialClass::kHidden || cars::is_blur_rim_technique(s.technique)) && !s.indices.empty())
      lods.insert(s.lod);
  if (min_lod > 0 && !stub_pool(part.lod_vertices)) {
    for (int32_t lod : lods) {
      if (lod >= min_lod) return lod;
    }
    int32_t highest_ext = -1;
    for (int32_t lod : lods) {
      if (lod >= 1) highest_ext = lod;
    }
    if (highest_ext >= 1) return highest_ext;
  }
  // A LOD0 pool with under a quarter of the LOD1-5 pool's vertices is a
  // stand-in too (some rims: 74 against about 2,300).
  const bool lod0_coarse = lods.count(0) && lods.size() > 1 &&
                           part.lod0_vertices.size() * 4 < part.lod_vertices.size();
  for (int32_t lod : lods) {
    if (lod == 0 && lod0_coarse) continue;
    if (!stub_pool(lod == 0 ? part.lod0_vertices : part.lod_vertices)) return lod;
  }
  return -1;
}

int32_t far_lod_for(const bake::Part& part, int32_t near_lod) {
  if (near_lod < 0 || stub_pool(part.lod_vertices)) return -1;
  std::set<int32_t> lods;
  for (const auto& s : part.subsections)
    if (s.material != MaterialClass::kHidden && !s.indices.empty() && s.lod > near_lod)
      lods.insert(s.lod);
  // Prefer LOD1/LOD2 for LOD0 guest cars and LOD2/LOD3 for LOD1 race opponents so distant cars
  // step smoothly without collapsing to ultra-blocky LOD5.
  const int32_t want_lo = (near_lod == 0) ? 1 : 2;
  const int32_t want_hi = (near_lod == 0) ? 2 : 3;
  for (int32_t lod : lods) {
    if (lod >= want_lo && lod <= want_hi) return lod;
  }
  return lods.empty() ? -1 : *lods.begin();
}

bool placeholder(const bake::Part& part) { return best_lod(part) < 0; }

Showroom::~Showroom() {
  clear_smash_hide_state();
  clear_world_cutout_cache();
  VkDevice d = r_.device_;
  if (!d) return;
  if (!skip_wait_idle_on_destroy_) r_.wait_idle();
  rt_pipeline_.reset();
  rt_scene_.reset();
  drop_pending_world();
  drop_fading_world(true);
  stop_reaper();
  gpu_world_.reset();
  if (!guest_) r_.set_scene({});
  for (auto& t : gpu_textures_) r_.destroy_image(t);
  r_.destroy_image(custom_livery_img_);
  r_.destroy_image(environment_);
  r_.destroy_image(shared_dirt_pattern_);
  r_.destroy_image(shared_dirt_mask_);
  r_.destroy_image(car_dirt_mask_);
  r_.destroy_image(shared_glass_crack_);
  r_.destroy_image(driver_tex_);
  for (auto& dt : driver_traffic_tex_) r_.destroy_image(dt);
  r_.destroy_buffer(vertex_buffer_);
  r_.destroy_buffer(index_buffer_);
  destroy_ubo_ring(frame_buffer_);
  destroy_ubo_ring(shadow_frame_buffer_);
  destroy_ubo_ring(shadow_frame_mid_buffer_);
  destroy_ubo_ring(shadow_frame_far_buffer_);
  destroy_ubo_ring(env_frame_buffer_);
  destroy_ubo_ring(env_sky_ubo_);
  if (env_world_opaque_) vkDestroyPipeline(d, env_world_opaque_, nullptr);
  if (env_world_coverage_) vkDestroyPipeline(d, env_world_coverage_, nullptr);
  if (env_car_opaque_) vkDestroyPipeline(d, env_car_opaque_, nullptr);
  if (env_sky_pipe_base_) vkDestroyPipeline(d, env_sky_pipe_base_, nullptr);
  if (env_sky_pipe_layers_) vkDestroyPipeline(d, env_sky_pipe_layers_, nullptr);
  if (env_prefilter_pipe_) vkDestroyPipeline(d, env_prefilter_pipe_, nullptr);
  if (env_prefilter_pipe_layout_) vkDestroyPipelineLayout(d, env_prefilter_pipe_layout_, nullptr);
  if (env_prefilter_set_layout_) vkDestroyDescriptorSetLayout(d, env_prefilter_set_layout_, nullptr);
  if (env_pool_) vkDestroyDescriptorPool(d, env_pool_, nullptr);
  if (dyn_env_mip0_cube_) vkDestroyImageView(d, dyn_env_mip0_cube_, nullptr);
  for (uint32_t m = 0; m < kDynEnvMips; ++m)
    for (int i = 0; i < 6; ++i)
      if (dyn_env_mip_faces_[m][i]) vkDestroyImageView(d, dyn_env_mip_faces_[m][i], nullptr);
  for (int i = 0; i < 6; ++i)
    if (dyn_env_faces_[i]) vkDestroyImageView(d, dyn_env_faces_[i], nullptr);
  r_.destroy_image(dyn_env_);
  r_.destroy_image(dyn_env_depth_);
  r_.destroy_image(mirror_tex_);
  r_.destroy_image(mirror_depth_);
  r_.destroy_buffer(world_vertices_);
  r_.destroy_buffer(world_indices_);
  destroy_dyn_buffer(overlay_buf_);
  cleanup_offscreen_extra_pipelines();
  for (auto& [record, t] : world_textures_) r_.destroy_image(t);
  {
    std::lock_guard<std::mutex> qlock(deferred_uploads_mutex_);
    for (auto& item : deferred_world_textures_) {
      if (item.precreated.image) r_.destroy_image(item.precreated);
    }
    deferred_world_textures_.clear();
    queued_deferred_records_.clear();
  }
  for (VkDescriptorPool p : world_pools_) vkDestroyDescriptorPool(d, p, nullptr);
  if (sampler_) vkDestroySampler(d, sampler_, nullptr);
  if (world_clamp_sampler_) vkDestroySampler(d, world_clamp_sampler_, nullptr);
  if (material_pool_) vkDestroyDescriptorPool(d, material_pool_, nullptr);
  if (pool_) vkDestroyDescriptorPool(d, pool_, nullptr);
  for (VkPipeline p : {opaque_, opaque_after_z_, opaque_drive_, opaque_drive_day_, opaque_drive_clean_,
                       opaque_drive_night_clean_, opaque_drive_after_z_,
                       opaque_inst_, opaque_inst_day_, opaque_inst_after_z_, opaque_cutout_, opaque_cutout_after_z_,
                       opaque_fade_,
                       car_z_prepass_, glass_, glass_mul_, glass_add_, mask_,
                       contact_shadow_pipe_, world_opaque_, world_opaque_day_, world_opaque_after_z_,
                       world_opaque_dither_, world_opaque_dither_day_, world_z_prepass_, world_coverage_,
                       world_coverage_day_, world_billboard_, world_alpha_, world_alpha_day_, world_water_,
                       shadow_world_, shadow_cutout_, shadow_car_,
                       sky_pipe_base_, sky_pipe_layers_, stars_pipe_})
    if (p) vkDestroyPipeline(d, p, nullptr);
  if (contact_shadow_pipe_layout_) vkDestroyPipelineLayout(d, contact_shadow_pipe_layout_, nullptr);
  if (sky_pipe_layout_) vkDestroyPipelineLayout(d, sky_pipe_layout_, nullptr);
  if (stars_pipe_layout_) vkDestroyPipelineLayout(d, stars_pipe_layout_, nullptr);
  if (sky_set_layout_) vkDestroyDescriptorSetLayout(d, sky_set_layout_, nullptr);
  if (sky_pool_) vkDestroyDescriptorPool(d, sky_pool_, nullptr);
  destroy_ubo_ring(sky_ubo_);
  r_.destroy_buffer(star_vertices_);
  r_.destroy_image(sky_sun_);
  for (auto& m : sky_moons_) r_.destroy_image(m);
  r_.destroy_image(sky_dither_);
  r_.destroy_image(sky_far_f_);
  r_.destroy_image(sky_far_b_);
  r_.destroy_image(sky_far_mask_);
  r_.destroy_image(sky_close_ad_f_);
  r_.destroy_image(sky_close_ad_b_);
  r_.destroy_image(sky_close_am_f_);
  r_.destroy_image(sky_close_am_b_);
  r_.destroy_image(sky_close_tb_f_);
  r_.destroy_image(sky_close_tb_b_);
  if (glow_pipe_) vkDestroyPipeline(d, glow_pipe_, nullptr);
  if (glow_pipe_layout_) vkDestroyPipelineLayout(d, glow_pipe_layout_, nullptr);
  if (glow_set_layout_) vkDestroyDescriptorSetLayout(d, glow_set_layout_, nullptr);
  if (glow_pool_) vkDestroyDescriptorPool(d, glow_pool_, nullptr);
  destroy_dyn_buffer(glow_buf_);
  for (auto& g : glow_tex_) r_.destroy_image(g);
  r_.destroy_image(headlight_cookie_);
  destroy_ubo_ring(headlights_ubo_);
  destroy_dyn_buffer(car_inst_buf_);
  r_.destroy_buffer(empty_inst_ssbo_);
  destroy_dyn_buffer(particle_buf_);
  destroy_dyn_buffer(skid_asphalt_buf_);
  destroy_dyn_buffer(skid_rut_buf_);
  destroy_dyn_buffer(debris_buf_);
  for (auto& [_, pm] : pgeo_gpu_meshes_) {
    r_.destroy_buffer(pm.vb);
    r_.destroy_buffer(pm.ib);
  }
  pgeo_gpu_meshes_.clear();
  for (auto& [_, pt] : pgeo_textures_) {
    r_.destroy_image(pt);
  }
  pgeo_textures_.clear();
  pgeo_tex_sets_.clear();
  pgeo_active_draws_.clear();
  destroy_dyn_buffer(spectator_buf_);
  r_.destroy_image(spectator_atlas_);
  spectator_set_ = VK_NULL_HANDLE;
  destroy_dyn_buffer(showcase_buf_);
  destroy_dyn_buffer(driver_buf_);
  r_.destroy_image(showcase_tex_);
  r_.destroy_image(particle_atlas_);
  r_.destroy_image(skid_asphalt_tex_);
  r_.destroy_image(skid_rut_tex_);
  if (particle_alpha_pipe_) vkDestroyPipeline(d, particle_alpha_pipe_, nullptr);
  if (particle_add_pipe_) vkDestroyPipeline(d, particle_add_pipe_, nullptr);
  if (particle_pipe_layout_) vkDestroyPipelineLayout(d, particle_pipe_layout_, nullptr);
  if (particle_set_layout_) vkDestroyDescriptorSetLayout(d, particle_set_layout_, nullptr);
  if (particle_pool_) vkDestroyDescriptorPool(d, particle_pool_, nullptr);
  if (particle_sampler_) vkDestroySampler(d, particle_sampler_, nullptr);
  if (particle_depth_sampler_) vkDestroySampler(d, particle_depth_sampler_, nullptr);
  if (skid_pipe_) vkDestroyPipeline(d, skid_pipe_, nullptr);
  if (skid_pipe_layout_) vkDestroyPipelineLayout(d, skid_pipe_layout_, nullptr);
  if (skid_set_layout_) vkDestroyDescriptorSetLayout(d, skid_set_layout_, nullptr);
  if (skid_pool_) vkDestroyDescriptorPool(d, skid_pool_, nullptr);
  if (skid_sampler_) vkDestroySampler(d, skid_sampler_, nullptr);
  r_.destroy_image(flat_normal_tex_);
  if (world_pipeline_layout_) vkDestroyPipelineLayout(d, world_pipeline_layout_, nullptr);
  if (pipeline_layout_) vkDestroyPipelineLayout(d, pipeline_layout_, nullptr);
  if (frame_layout_) vkDestroyDescriptorSetLayout(d, frame_layout_, nullptr);
  if (world_material_layout_) vkDestroyDescriptorSetLayout(d, world_material_layout_, nullptr);
  if (material_layout_) vkDestroyDescriptorSetLayout(d, material_layout_, nullptr);
}

bool Showroom::load(const std::filesystem::path& bake_dir, const std::string& car,
                    const ShowroomOptions& options, std::string& error) {
  car_ = {};
  wheel_ = {};
  tyre_ = {};
  tyre_textures_ = {};
  options_ = options;
  const std::filesystem::path disc_root =
      !options_.game_root.empty() ? options_.game_root : DiscCarCache::instance().configured_game_root();
  if (options_.game_root.empty() && !disc_root.empty()) options_.game_root = disc_root;
  const std::filesystem::path shared_key = !bake_dir.empty() ? bake_dir : disc_root;
  // Keep shared_ loaded across hot car reloads when bake_dir / disc_root hasn't changed.
  if (shared_bake_dir_ != shared_key) {
    shared_ = {};
    shader_settings_ = {};
    shared_bake_dir_.clear();
  }
  if (!shader_settings_.loaded_from_xml && !disc_root.empty()) {
    // Process-wide cache for Shared.zip ShaderSettings so guest/AI/switch Showrooms never re-parse XML.
    static std::mutex s_shader_settings_mu;
    static std::unordered_map<std::string, decltype(shader_settings_)> s_shader_settings_cache;
    const std::string dkey = disc_root.string();
    bool hit = false;
    {
      std::lock_guard<std::mutex> lk(s_shader_settings_mu);
      if (auto it = s_shader_settings_cache.find(dkey); it != s_shader_settings_cache.end()) {
        shader_settings_ = it->second;
        hit = true;
      }
    }
    if (!hit) {
      const auto shared_zip = disc_root / "media" / "cars" / "Shared.zip";
      std::error_code sec;
      if (std::filesystem::is_regular_file(shared_zip, sec)) {
        cars::load_shader_settings(shared_zip, shader_settings_, nullptr);
      }
      std::lock_guard<std::mutex> lk(s_shader_settings_mu);
      s_shader_settings_cache[dkey] = shader_settings_;
    }
  }
  reset_car_load_state();
  std::string err;
  const std::string car_name = lower(car);
  auto try_read_bake = [&](const std::filesystem::path& rel, bake::Bake& dst, std::string& out_err) -> bool {
    const auto resolved = bake_dir.empty() ? cars::mods::resolve_bake(rel) : cars::mods::resolve(bake_dir / rel);
    if (resolved.empty()) return false;
    std::error_code ec;
    if (!std::filesystem::is_regular_file(resolved, ec)) return false;
    return bake::read_file(resolved, dst, &out_err);
  };
  const bool loaded_bake = try_read_bake(std::filesystem::path("cars") / (car_name + ".shiftbake"), car_, err);
  const bool bake_id_mismatch =
      loaded_bake && options_.car_id > 0 && car_.car.car_id > 0 && car_.car.car_id != options_.car_id && !disc_root.empty();
  if (!loaded_bake || bake_id_mismatch) {
    std::string disc_err;
    if (disc_root.empty() || !DiscCarCache::instance().load_car(disc_root, car_name, options_.car_id, car_, &disc_err)) {
      if (!loaded_bake) {
        error = car_name + ": " + (!err.empty() ? err : (!disc_err.empty() ? disc_err : "not found"));
        return false;
      }
    }
  }
  bake::CarInfo& info = car_.car;
  if (options_.match_rgb >= 0) {
    bool found = false;
    for (size_t i = 0; i < info.colours.size() && !found; ++i)
      if (int64_t(info.colours[i].rgb) == options_.match_rgb) {
        options_.colour = i;
        found = true;
      }
    if (!found) notes_.push_back("no colour row with the requested sRGB: drawing colour " +
                                 std::to_string(options_.colour));
  }
  if (options_.match_sequence >= 0) {
    bool found = false;
    for (size_t i = 0; i < info.colours.size() && !found; ++i)
      if (info.colours[i].sequence == options_.match_sequence) {
        options_.colour = i;
        found = true;
      }
    if (!found) {
      options_.colour = 0;
      notes_.push_back("no colour with Sequence " + std::to_string(options_.match_sequence) + ": the lowest");
    }
  }

  // Apply fitted visual overrides (tyre widths, rim diameters, ride height,
  // CarTrackOffsets, caliper angles, aftermarket rim, per-car tyre).
  const cars::VisualSetup& vis = options_.visual;
  // Capture stock rim/tyre dimensions before applying overrides so upgraded
  // rims & widths preserve the stock rolling outer radius (thinning sidewall).
  const std::array<int64_t, 2> stock_rim_in = {
      (vis.active && vis.stock_rim_inches[0] > 0) ? vis.stock_rim_inches[0] : info.rim_inches[0],
      (vis.active && vis.stock_rim_inches[1] > 0) ? vis.stock_rim_inches[1] : info.rim_inches[1]};
  const std::array<int64_t, 2> stock_width_mm = {
      (vis.active && vis.stock_tyre_width_mm[0] > 0) ? vis.stock_tyre_width_mm[0] : info.tyre_width_mm[0],
      (vis.active && vis.stock_tyre_width_mm[1] > 0) ? vis.stock_tyre_width_mm[1] : info.tyre_width_mm[1]};
  const std::array<int64_t, 2> stock_aspect = {
      (vis.active && vis.stock_tyre_aspect[0] > 0) ? vis.stock_tyre_aspect[0] : info.tyre_aspect[0],
      (vis.active && vis.stock_tyre_aspect[1] > 0) ? vis.stock_tyre_aspect[1] : info.tyre_aspect[1]};
  if (vis.active) {
    for (size_t a = 0; a < 2; ++a) {
      if (vis.tyre_width_mm[a] > 0) info.tyre_width_mm[a] = vis.tyre_width_mm[a];
      if (vis.rim_inches[a] > 0) info.rim_inches[a] = vis.rim_inches[a];
      if (vis.ride_height_m[a] >= 0.0f) info.ride_height[a] = vis.ride_height_m[a];
      if (vis.has_caliper_angle_override) info.caliper_angle[a] = vis.caliper_angle_deg[a];
    }
    if (!vis.wheel_media.empty()) info.wheel_media = lower(vis.wheel_media);
    // Recompute lift, pitch, and wheel centres for upgraded stance / track offsets.
    if (info.has_body && info.wheelbase > 0.0f) {
      info.lift = (info.ride_height[0] + info.ride_height[1]) * 0.5f - info.body_bottom_y;
      info.pitch = std::atan((info.ride_height[1] - info.ride_height[0]) / info.wheelbase);
      const float cs = std::cos(info.pitch), sn = std::sin(info.pitch);
      const size_t wheel_rows[4] = {5, 6, 8, 7};
      for (size_t w = 0; w < 4; ++w) {
        const size_t axle = w < 2 ? 0 : 1;
        const float width = float(info.tyre_width_mm[axle]) / 1000.0f;
        const float outer = cars::compute_tire_outer_radius_m(stock_rim_in[axle], stock_width_mm[axle],
                                                              stock_aspect[axle], info.rim_inches[axle],
                                                              info.tyre_width_mm[axle]);
        const float side = (w % 2 == 0) ? -1.0f : 1.0f;
        const float track_x = (info.track_outer[axle] - width) * 0.5f + vis.track_offset_m[axle];
        const float bx = side * track_x;
        const float by = outer;
        const float bz = info.part_positions[wheel_rows[w]][2];
        info.wheel_centres_body[w] = {bx, by, bz};
        const float y = by - info.lift;
        info.wheel_centres[w] = {bx, cs * y + sn * bz, sn * y - cs * bz};
      }
    }
  }

  // Per-car tyre check (FJ Cruiser TOY_FJCruiser_12, Raptor, Wrangler, H1):
  // prefer the car's own TireA<MediaName> geometry if available in bake or disc,
  // and allow compound texture swapping onto TireB<MediaName> / TireC<MediaName>
  // when present (e.g. TireBFOR_SVTRaptor_12.zip, TireCFOR_SVTRaptor_12.zip).
  std::string want_tyre = vis.active && !vis.tyre_media_override.empty()
                              ? lower(vis.tyre_media_override)
                              : cars::per_car_tyre_media(info.media_name);
  auto try_load_tyre_tex_pack = [&](const std::string& media) -> bool {
    if (media.empty()) return false;
    std::error_code tec;
    if (!bake_dir.empty() &&
        std::filesystem::exists(cars::mods::resolve(bake_dir / "wheels" / (media + ".shiftbake")), tec)) {
      info.tyre_texture_media = media;
      return true;
    }
    if (!disc_root.empty() && DiscCarCache::instance().load_wheel(disc_root, media, true, tyre_textures_, nullptr)) {
      info.tyre_texture_media = media;
      return true;
    }
    return false;
  };
  if (!want_tyre.empty()) {
    if (info.tyre_media == cars::kTyreModel) {
      std::error_code tec;
      if (!bake_dir.empty() &&
          std::filesystem::exists(cars::mods::resolve(bake_dir / "wheels" / (want_tyre + ".shiftbake")), tec)) {
        info.tyre_media = want_tyre;
        info.tyre_texture_media = want_tyre;
      } else if (!disc_root.empty() &&
                 DiscCarCache::instance().load_wheel(disc_root, want_tyre, true, tyre_, nullptr)) {
        info.tyre_media = want_tyre;
        info.tyre_texture_media = want_tyre;
      }
    }
    if (vis.active && want_tyre.size() > 5 && want_tyre.rfind("tirea", 0) == 0) {
      const char letter = cars::tire_compound_texture_letter(vis.tire_compound_level);
      if (letter != 'a') {
        const std::string comp_media = std::string("tire") + letter + want_tyre.substr(5);
        if (!try_load_tyre_tex_pack(comp_media)) {
          info.tyre_texture_media = want_tyre;
        }
      } else {
        info.tyre_texture_media = want_tyre;
      }
    }
  } else if (vis.active) {
    // Select TireA (stock/street, <2), TireB (sport, ==2), or TireC (race/rally, >2)
    // matching List_UpgradeTireCompound.Level; at TU4 Rally Level 5 / TireCompoundID 9 prefer
    // a dedicated rally tyre texture pack if present on disc, else TireC.
    if ((vis.has_rally_tires || vis.tire_compound_level >= 5) &&
        (try_load_tyre_tex_pack("tirerally") || try_load_tyre_tex_pack("tired"))) {
      // Dedicated rally tyre texture archive loaded.
    } else {
      const char letter = cars::tire_compound_texture_letter(vis.tire_compound_level);
      info.tyre_texture_media = std::string("tire") + letter;
    }
  }

  // Load rim: pre-baked .shiftbake first, then on-demand from disc/packages
  // (covers zero-bake mode and all 285+ aftermarket rims in List_Wheels).
  if (!try_read_bake(std::filesystem::path("wheels") / (info.wheel_media + ".shiftbake"), wheel_, err)) {
    std::string disc_err;
    if (disc_root.empty() ||
        !DiscCarCache::instance().load_wheel(disc_root, info.wheel_media, false, wheel_, &disc_err)) {
      error = "wheel " + info.wheel_media + ": " + err + (disc_err.empty() ? "" : " (" + disc_err + ")");
      return false;
    }
  }
  // Extract representative linear OEM wheel albedo from the wheel texture's coarsest mip
  // for RT/PT parity on unpainted stock wheels (Zonda R gold, Sesto Elemento black, Veyron SS orange).
  {
    const bake::Texture* wtex = nullptr;
    for (const auto& tx : wheel_.textures) {
      const std::string tn = lower(tx.name);
      if (tn == "wheel_lod0.xds") {
        wtex = &tx;
        break;
      }
      if (!wtex && tn == "wheel.xds") wtex = &tx;
    }
    if (wtex && !wtex->levels.empty()) {
      const auto& lvl = wtex->levels.back();
      double sr = 0.0, sg = 0.0, sb = 0.0;
      size_t cnt = 0;
      auto acc_565 = [&](uint16_t c) {
        sr += double((c >> 11) & 31u) / 31.0;
        sg += double((c >> 5) & 63u) / 63.0;
        sb += double(c & 31u) / 31.0;
        ++cnt;
      };
      if (wtex->format == bake::TextureFormat::kRgba8) {
        const size_t n = lvl.data.size() / 4u;
        for (size_t i = 0; i < n; ++i) {
          sr += double(lvl.data[i * 4u + 0]) / 255.0;
          sg += double(lvl.data[i * 4u + 1]) / 255.0;
          sb += double(lvl.data[i * 4u + 2]) / 255.0;
          ++cnt;
        }
      } else if (wtex->format == bake::TextureFormat::kBc1) {
        for (size_t off = 0; off + 8u <= lvl.data.size(); off += 8u) {
          const uint16_t c0 = uint16_t(lvl.data[off] | (uint16_t(lvl.data[off + 1u]) << 8));
          const uint16_t c1 = uint16_t(lvl.data[off + 2u] | (uint16_t(lvl.data[off + 3u]) << 8));
          acc_565(c0);
          acc_565(c1);
        }
      } else if (wtex->format == bake::TextureFormat::kBc2 || wtex->format == bake::TextureFormat::kBc3) {
        for (size_t off = 0; off + 16u <= lvl.data.size(); off += 16u) {
          const uint16_t c0 = uint16_t(lvl.data[off + 8u] | (uint16_t(lvl.data[off + 9u]) << 8));
          const uint16_t c1 = uint16_t(lvl.data[off + 10u] | (uint16_t(lvl.data[off + 11u]) << 8));
          acc_565(c0);
          acc_565(c1);
        }
      }
      if (cnt > 0) {
        float mr = float(sr / double(cnt));
        float mg = float(sg / double(cnt));
        float mb = float(sb / double(cnt));
        if (wtex->srgb) {
          mr = srgb_to_linear(mr);
          mg = srgb_to_linear(mg);
          mb = srgb_to_linear(mb);
        }
        stock_rim_rgb_[0] = std::clamp(mr, 0.02f, 0.90f);
        stock_rim_rgb_[1] = std::clamp(mg, 0.02f, 0.90f);
        stock_rim_rgb_[2] = std::clamp(mb, 0.02f, 0.90f);
        has_stock_rim_rgb_ = true;
      }
    }
  }
  // Process-wide cache for shared.shiftbake (19.6 MiB) and tyre .shiftbake packs so guest,
  // traffic, race-pack, and hot-switched Showrooms avoid re-reading & decoding ~21 MiB from disk.
  using BakePkg = decltype(tyre_);
  static std::mutex s_pkg_cache_mu;
  static std::unordered_map<std::string, std::shared_ptr<const BakePkg>> s_pkg_cache;
  auto cached_read_bake = [&](const std::filesystem::path& rel, BakePkg& dst, std::string& e) -> bool {
    if (bake_dir.empty()) return false;
    const std::string pkey = (bake_dir / rel).string();
    std::shared_ptr<const BakePkg> cached_sp;
    {
      std::lock_guard<std::mutex> lk(s_pkg_cache_mu);
      if (auto it = s_pkg_cache.find(pkey); it != s_pkg_cache.end() && it->second) {
        cached_sp = it->second;
      }
    }
    if (cached_sp) {
      dst = *cached_sp;
      return true;
    }
    BakePkg loaded;
    if (!try_read_bake(rel, loaded, e)) return false;
    auto sp = std::make_shared<BakePkg>(std::move(loaded));
    {
      std::lock_guard<std::mutex> lk(s_pkg_cache_mu);
      s_pkg_cache[pkey] = sp;
    }
    dst = *sp;
    return true;
  };

  if (tyre_.models.empty()) {
    if (!cached_read_bake(std::filesystem::path("wheels") / (info.tyre_media + ".shiftbake"), tyre_, err)) {
      std::string disc_err;
      if (disc_root.empty() ||
          !DiscCarCache::instance().load_wheel(disc_root, info.tyre_media, true, tyre_, &disc_err)) {
        error = !err.empty() ? err : disc_err;
        return false;
      }
    }
  }
  if (tyre_textures_.textures.empty()) {
    if (info.tyre_texture_media == info.tyre_media && !tyre_.textures.empty()) {
      tyre_textures_ = tyre_;
    } else if (!cached_read_bake(std::filesystem::path("wheels") / (info.tyre_texture_media + ".shiftbake"),
                                 tyre_textures_, err) &&
               !cached_read_bake(std::filesystem::path("wheels") / (std::string(cars::kTyreTextures) + ".shiftbake"),
                                 tyre_textures_, err)) {
      std::string disc_err;
      const bool ok_own =
          !disc_root.empty() &&
          DiscCarCache::instance().load_wheel(disc_root, info.tyre_texture_media, true, tyre_textures_, &disc_err);
      const bool ok_shared =
          ok_own || (!disc_root.empty() &&
                     DiscCarCache::instance().load_wheel(disc_root, cars::kTyreTextures, true, tyre_textures_, &disc_err));
      if (!ok_shared) {
        error = !err.empty() ? err : disc_err;
        return false;
      }
    }
  }
  if (shared_.textures.empty()) {
    if (!cached_read_bake("shared.shiftbake", shared_, err)) {
      std::string disc_err;
      if (disc_root.empty() || !DiscCarCache::instance().load_shared(disc_root, shared_, &disc_err)) {
        error = !err.empty() ? err : disc_err;
        return false;
      }
    }
    shared_bake_dir_ = shared_key;
  }

  // On-demand load of car interior_emissive_LOD0.xds, per-car dirt_mask.xds,
  // CarAttribs.xml (DriverHandsOffset/Scale, CockpitWheel offsets, <Gauges> TickMarks),
  // and per-car shader overrides (ColorShaderSettings1..17.xml, RimShaderSettings.xml,
  // BrakeShaderSettings.xml, ShaderSettings.xml).
  {
    bool has_emissive = false;
    bool has_dirt_mask = false;
    for (const auto& tx : car_.textures) {
      const std::string tn = lower(tx.name);
      if (tn == "interior_emissive_lod0.xds") has_emissive = true;
      if (tn == "dirt_mask.xds" || tn == "dirt_mask_lod0.xds") has_dirt_mask = true;
    }
    if (!disc_root.empty()) {
      cars::FolderRef ref;
      const cars::ShaderFinishParams& base_fp = shader_settings_.normal;
      std::map<int, bool> metallic_by_seq;
      for (size_t ci = 0; ci < info.colours.size(); ++ci) {
        metallic_by_seq[int(info.colours[ci].sequence)] = info.colours[ci].metallic;
        metallic_by_seq.emplace(int(ci + 1), info.colours[ci].metallic);
      }
      if (DiscCarCache::instance().find_car_ref(disc_root, info.media_name, ref) &&
          (ref.kind == cars::FolderRef::Kind::kArchive || ref.kind == cars::FolderRef::Kind::kDirectory)) {
        cars::load_car_shader_overrides(ref.path, car_shader_overrides_, &base_fp, nullptr,
                                        &shader_settings_.metallic, &metallic_by_seq);
      }
      cars::Folder folder;
      if (!guest_ && open_disc_car_folder(disc_root, info.media_name, folder)) {
        std::vector<uint8_t> bytes;
        if (!has_emissive && folder.read("interior_emissive_lod0.xds", bytes, nullptr)) {
          auto xds = fh1::decode_xds(bytes);
          if (!xds.levels.empty() && !xds.levels[0].rgba.empty()) {
            bake::Texture bt;
            bt.name = "interior_emissive_lod0.xds";
            bt.format = bake::TextureFormat::kRgba8;
            bt.levels.push_back({xds.levels[0].width, xds.levels[0].height, std::move(xds.levels[0].rgba)});
            car_.textures.push_back(std::move(bt));
          }
        }
        if (!has_dirt_mask) {
          for (const char* dm_name : {"dirt_mask.xds", "dirt_mask_lod0.xds"}) {
            bytes.clear();
            if (folder.read(dm_name, bytes, nullptr) && !bytes.empty()) {
              fh1::XdsBlocks blocks;
              if (fh1::extract_xds_blocks(bytes, blocks, nullptr) && !blocks.levels.empty()) {
                bake::Texture bt;
                bt.name = dm_name;
                bt.format = bake::TextureFormat(uint32_t(blocks.format));
                bt.swizzle = blocks.swizzle;
                for (auto& l : blocks.levels) bt.levels.push_back({l.width, l.height, std::move(l.blocks)});
                car_.textures.push_back(std::move(bt));
                has_dirt_mask = true;
                break;
              }
            }
          }
        }
        bytes.clear();
        if (folder.read("carattribs.xml", bytes, nullptr) && !bytes.empty()) {
          const ParsedCarAttribs ca =
              parse_car_attribs_xml(std::string(reinterpret_cast<const char*>(bytes.data()), bytes.size()));
          driver_hands_offset_ = ca.driver_hands_offset;
          driver_hands_scale_ = ca.driver_hands_scale;
          if (ca.has_wheel_pos) {
            car_attribs_wheel_pos_ = ca.wheel_pos_offset;
            cockpit_wheel_pos_offset_ = ca.wheel_pos_offset;
          }
          if (ca.has_wheel_rot) {
            car_attribs_wheel_rot_rad_ = ca.wheel_rot_offset_deg * (3.14159265358979323846f / 180.0f);
            cockpit_wheel_rot_offset_rad_ = car_attribs_wheel_rot_rad_;
          }
          gauge_calibration_ = ca.gauges;
        }
        // DLC / package fallback when load_car_shader_overrides couldn't open a standalone zip.
        if (!car_shader_overrides_.loaded_any) {
          for (const auto& mname : folder.names()) {
            const std::string ml = lower(mname);
            if (!ends_with(ml, ".xml")) continue;
            bytes.clear();
            if (!folder.read(mname, bytes, nullptr) || bytes.empty()) continue;
            const std::string_view xml_sv(reinterpret_cast<const char*>(bytes.data()), bytes.size());
            if (ml == "rimshadersettings.xml") {
              if (cars::parse_rim_shader_settings_xml(xml_sv, car_shader_overrides_.rim))
                car_shader_overrides_.loaded_any = true;
            } else if (ml == "brakeshadersettings.xml") {
              cars::ShaderFinishParams bp = base_fp;
              if (cars::parse_shader_settings_xml_technique(xml_sv, "caliper", bp) ||
                  cars::parse_shader_settings_xml_technique(xml_sv, "brake", bp) ||
                  cars::parse_shader_settings_xml(xml_sv, bp)) {
                car_shader_overrides_.brake.params = bp;
                car_shader_overrides_.brake.has_override = true;
                car_shader_overrides_.loaded_any = true;
              }
            } else if (ml.rfind("colorshadersettings", 0) == 0 && ml.size() > 23) {
              const std::string num_s = ml.substr(19, ml.size() - 23);
              char* stop = nullptr;
              const long idx = std::strtol(num_s.c_str(), &stop, 10);
              if (stop == num_s.c_str() + num_s.size() && idx >= 0 && idx <= 256) {
                auto mit = metallic_by_seq.find(int(idx));
                const bool use_met = (mit != metallic_by_seq.end() && mit->second);
                cars::ShaderFinishParams fp = use_met ? shader_settings_.metallic : base_fp;
                if (cars::parse_shader_settings_xml(xml_sv, fp)) {
                  car_shader_overrides_.color_overrides[int(idx)] = fp;
                  car_shader_overrides_.loaded_any = true;
                }
              }
            } else if (ml == "shadersettings.xml") {
              (void)cars::parse_car_shader_settings_xml(xml_sv, car_shader_overrides_);
            }
          }
        }
      }
    }
  }

  CarAnimEventsFlags anim_flags;
  if (!disc_root.empty() && !info.media_name.empty()) {
    static std::mutex s_anim_cache_mtx;
    static std::unordered_map<std::string, CarAnimEventsFlags> s_anim_events_cache;
    const std::string cache_key = lower(disc_root.string() + "|" + info.media_name);
    bool cached = false;
    {
      std::lock_guard<std::mutex> lock(s_anim_cache_mtx);
      if (auto it = s_anim_events_cache.find(cache_key); it != s_anim_events_cache.end()) {
        anim_flags = it->second;
        cached = true;
      }
    }
    if (!cached) {
      cars::Folder folder;
      if (open_disc_car_folder(disc_root, info.media_name, folder)) {
        std::vector<uint8_t> xml_bytes;
        if (folder.read("caranimationevents.xml", xml_bytes, nullptr) && !xml_bytes.empty()) {
          anim_flags = parse_car_anim_events_xml(std::string(xml_bytes.begin(), xml_bytes.end()));
        }
      }
      std::lock_guard<std::mutex> lock(s_anim_cache_mtx);
      s_anim_events_cache[cache_key] = anim_flags;
    }
  }

  std::array<bake::Model, 2> upg_rotor, upg_caliper;
  std::array<bool, 2> has_upg_rotor{false, false}, has_upg_caliper{false, false};
  if (vis.active && !options_.game_root.empty()) {
    for (int a = 0; a < 2; ++a) {
      if (vis.brakes[size_t(a)].level >= 1 && vis.brakes[size_t(a)].size_in > 0) {
        has_upg_rotor[size_t(a)] =
            cars::load_brake_model(options_.game_root, vis.brakes[size_t(a)].size_in, vis.brakes[size_t(a)].type_id,
                                   vis.brakes[size_t(a)].pistons, true, upg_rotor[size_t(a)], nullptr);
        has_upg_caliper[size_t(a)] =
            cars::load_brake_model(options_.game_root, vis.brakes[size_t(a)].size_in, vis.brakes[size_t(a)].type_id,
                                   vis.brakes[size_t(a)].pistons, false, upg_caliper[size_t(a)], nullptr);
      }
    }
  }
  return assemble_loaded_bakes(car_name, anim_flags.has_rear_wing, anim_flags.has_headlight, anim_flags.has_engine_vent,
                               upg_rotor, has_upg_rotor, upg_caliper, has_upg_caliper, stock_rim_in, stock_width_mm,
                               stock_aspect, error);
}

uint32_t Showroom::texture_index(const std::string& slot, const bake::Bake& pack, bool lod0, bool optional) {
  if (slot.empty()) return UINT32_MAX;
  const bake::Bake* source = nullptr;
  std::string member, key;
  bool allow_shared_fallback = false;
  if (slot == "@atlas") {
    const auto& colours = car_.car.colours;
    if (colours.empty()) return UINT32_MAX;
    const auto& colour = colours[std::min(options_.colour, colours.size() - 1)];
    member = lod0 && !colour.atlas_lod0.empty() ? colour.atlas_lod0 : colour.atlas_lod;
    if (member.empty()) member = colour.atlas_lod0;
    source = &car_;
    key = "car:" + member;
  } else if (slot.rfind("car:", 0) == 0) {
    member = slot.substr(4);
    source = &car_;
    key = slot;
    allow_shared_fallback = !optional;
  } else if (slot.rfind("wheel:", 0) == 0) {
    member = slot.substr(6);
    source = &pack;
    key = (&pack == &wheel_ ? "wheel:" : "tyre-model:") + member;
  } else if (slot.rfind("tyre:", 0) == 0) {
    member = tyre_texture_member(slot.substr(5), car_.car.tyre_texture_media);
    source = &tyre_textures_;
    key = "tyre:" + member;
  } else if (slot.rfind("shared:", 0) == 0) {
    member = slot.substr(7);
    source = &shared_;
    key = slot;
  } else if (slot == "livery_mask") {
    member = slot;
    source = &car_;
    key = "car:livery_mask";
  }
  if (!source) return UINT32_MAX;
  if (auto it = texture_by_key_.find(key); it != texture_by_key_.end()) {
    if (it->second != UINT32_MAX || optional) return it->second;
  }
  auto find_in = [](const bake::Bake& b, const std::string& name) -> const bake::Texture* {
    const std::string low = lower(name);
    for (const auto& t : b.textures) {
      if (t.name == name || lower(t.name) == low) return &t;
    }
    return nullptr;
  };
  const bake::Texture* found = find_in(*source, member);
  if (!found && allow_shared_fallback && source != &shared_) {
    const std::string shared_key = "shared:" + lower(member);
    if (auto it = texture_by_key_.find(shared_key); it != texture_by_key_.end() && it->second != UINT32_MAX) {
      texture_by_key_[key] = it->second;
      return it->second;
    }
    found = find_in(shared_, member);
    if (found) {
      const uint32_t index = uint32_t(textures_.size());
      textures_.push_back({found, shared_key});
      texture_by_key_[shared_key] = index;
      texture_by_key_[key] = index;
      return index;
    }
  }
  if (!found) {
    if (!optional) {
      if (texture_by_key_.find(key) == texture_by_key_.end()) {
        notes_.push_back("missing texture " + key);
      }
      texture_by_key_[key] = UINT32_MAX;
    }
    return UINT32_MAX;
  }
  const uint32_t index = uint32_t(textures_.size());
  textures_.push_back({found, key});
  texture_by_key_[key] = index;
  return index;
}


}  // namespace carview
