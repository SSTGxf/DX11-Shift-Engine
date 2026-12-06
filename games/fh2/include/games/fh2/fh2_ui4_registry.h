// Single-player UI4 scene registry for Forza Horizon 2 (Xbox 360, 4D530AA4).
#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "shift/vfs/vfs.h"

namespace shift::games::fh2 {

struct Fh2Ui4SceneEntry {
  std::string scene_id;
  std::string role;
  std::string bsg_vpath;
  bool present_on_vfs = false;
};

class Fh2Ui4SceneRegistry {
 public:
  size_t index(const shift::vfs::VirtualFileSystem& vfs);

  size_t registered_count() const { return scenes_.size(); }
  size_t present_count() const { return present_count_; }
  const Fh2Ui4SceneEntry* find(std::string_view scene_id) const;
  const std::vector<Fh2Ui4SceneEntry>& entries() const { return scenes_; }

 private:
  std::vector<Fh2Ui4SceneEntry> scenes_;
  std::map<std::string, size_t> index_by_lower_;
  size_t present_count_ = 0;
};

}  // namespace shift::games::fh2
