// FH1 direct-from-disc car/wheel/tyre/shared LRU cache (used by FH1 Showroom::load).
#pragma once

#include <cstdint>
#include <filesystem>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "cars/bake_format.h"
#include "cars/database.h"
#include "cars/sources.h"

namespace carview {

class Fh1DiscCarCache {
 public:
  static Fh1DiscCarCache& instance();

  void set_root(const std::filesystem::path& game_root, const std::filesystem::path& state_root);
  std::filesystem::path configured_game_root() const;

  bool discover_cars(const std::filesystem::path& game_root, const std::filesystem::path& state_root,
                     std::map<int64_t, std::string>& out_ids, std::vector<std::string>& out_media,
                     std::string* error);

  bool load_car(const std::filesystem::path& game_root, const std::string& car_name, int64_t car_id,
                cars::bake::Bake& out, std::string* error);

  bool load_wheel(const std::filesystem::path& game_root, const std::string& wheel_media, bool tyre,
                  cars::bake::Bake& out, std::string* error);

  bool load_shared(const std::filesystem::path& game_root, cars::bake::Bake& out, std::string* error);

  bool find_car_ref(const std::filesystem::path& game_root, const std::string& car_name, cars::FolderRef& out);

 private:
#ifdef __ANDROID__
  static constexpr size_t kMaxCachedCars = 2;
  static constexpr size_t kMaxCachedWheels = 4;
#else
  static constexpr size_t kMaxCachedCars = 32;
  static constexpr size_t kMaxCachedWheels = 32;
#endif

  using LruList = std::list<std::pair<std::string, std::shared_ptr<const cars::bake::Bake>>>;
  using LruMap = std::unordered_map<std::string, LruList::iterator>;

  static std::shared_ptr<const cars::bake::Bake> lru_get(LruList& lru, LruMap& map, const std::string& key);
  static void lru_put(LruList& lru, LruMap& map, const std::string& key,
                      std::shared_ptr<const cars::bake::Bake> val, size_t max_entries);

  void reset_locked();
  bool ensure_init_locked(const std::filesystem::path& req_game, const std::filesystem::path& req_state,
                          std::string* error);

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

}  // namespace carview
