// Pure-C++ resident world arena LRU allocator and vehicle/camera render helpers
// shared by Showroom and unit tests (no Vulkan or title-specific dependencies).
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <list>
#include <map>
#include <set>
#include <unordered_map>
#include <utility>
#include <vector>

namespace carview {

// O(1) LRU resident draw manager with O(log F) best-fit coalescing free-block
// allocators for the GPU-driven world's vertex and index arenas.
class WorldArenaLru {
 public:
  static constexpr uint32_t kNoSpace = 0xFFFFFFFFu;

  class FreeList {
   public:
    void reset(uint32_t capacity) {
      capacity_ = capacity;
      used_ = 0;
      by_offset_.clear();
      by_size_.clear();
      if (capacity > 0) {
        by_offset_[0] = capacity;
        by_size_.emplace(capacity, 0u);
      }
    }

    uint32_t allocate(uint32_t units) {
      if (units == 0) return 0;
      auto sit = by_size_.lower_bound({units, 0u});
      if (sit == by_size_.end()) return kNoSpace;
      const uint32_t sz = sit->first;
      const uint32_t off = sit->second;
      by_size_.erase(sit);
      by_offset_.erase(off);
      const uint32_t left = sz - units;
      if (left > 0) {
        by_offset_[off + units] = left;
        by_size_.emplace(left, off + units);
      }
      used_ += units;
      return off;
    }

    void free(uint32_t offset, uint32_t units) {
      if (units == 0) return;
      used_ -= std::min(used_, units);
      auto next = by_offset_.lower_bound(offset);
      if (next != by_offset_.end() && offset + units == next->first) {
        by_size_.erase({next->second, next->first});
        units += next->second;
        next = by_offset_.erase(next);
      }
      if (next != by_offset_.begin()) {
        auto prev = std::prev(next);
        if (prev->first + prev->second == offset) {
          by_size_.erase({prev->second, prev->first});
          offset = prev->first;
          units += prev->second;
          by_offset_.erase(prev);
        }
      }
      by_offset_[offset] = units;
      by_size_.emplace(units, offset);
    }

    uint32_t capacity() const { return capacity_; }
    uint32_t used() const { return used_; }
    uint32_t largest_free() const { return by_size_.empty() ? 0u : by_size_.rbegin()->first; }
    size_t free_ranges() const { return by_offset_.size(); }

   private:
    uint32_t capacity_ = 0;
    uint32_t used_ = 0;
    std::map<uint32_t, uint32_t> by_offset_;
    std::set<std::pair<uint32_t, uint32_t>> by_size_;
  };

  struct Entry {
    uint32_t vertex_base = 0, vertex_count = 0;
    uint32_t index_base = 0, index_count = 0;
    double origin_x = 0.0, origin_z = 0.0;
    uint32_t refs = 0;
    bool valid = false;
    uint64_t last_used = 0;
    uint64_t free_tag = 0;
    bool in_lru = false;
    std::list<uint64_t>::iterator lru_it{};
  };

  WorldArenaLru(uint32_t vertex_capacity = 0, uint32_t index_capacity = 0) { reset(vertex_capacity, index_capacity); }

  void reset(uint32_t vertex_capacity, uint32_t index_capacity) {
    map_.clear();
    unref_lru_.clear();
    vertices_.reset(vertex_capacity);
    indices_.reset(index_capacity);
    evictions_ = 0;
    has_no_evict_frame_ = false;
    no_evict_frame_ = 0;
  }

  Entry* acquire(uint64_t key, uint64_t generation) {
    auto it = map_.find(key);
    if (it == map_.end()) return nullptr;
    Entry& e = it->second;
    if (!e.valid && e.refs == 0) {
      if (e.in_lru) unref_lru_.erase(e.lru_it);
      vertices_.free(e.vertex_base, e.vertex_count);
      indices_.free(e.index_base, e.index_count);
      map_.erase(it);
      return nullptr;
    }
    if (e.refs == 0 && e.in_lru) {
      unref_lru_.erase(e.lru_it);
      e.in_lru = false;
    }
    ++e.refs;
    e.last_used = generation;
    return &e;
  }

  void mark_valid(uint64_t key) {
    auto it = map_.find(key);
    if (it != map_.end()) it->second.valid = true;
  }

  bool evict_oldest(uint64_t frames_done, std::vector<uint64_t>* evicted = nullptr) {
    if (unref_lru_.empty()) return false;
    if (has_no_evict_frame_ && frames_done <= no_evict_frame_) return false;
    for (auto it = unref_lru_.end(); it != unref_lru_.begin();) {
      --it;
      const uint64_t k = *it;
      auto mit = map_.find(k);
      if (mit == map_.end()) {
        it = unref_lru_.erase(it);
        continue;
      }
      Entry& e = mit->second;
      if (e.refs != 0 || e.free_tag > frames_done) continue;
      vertices_.free(e.vertex_base, e.vertex_count);
      indices_.free(e.index_base, e.index_count);
      unref_lru_.erase(it);
      map_.erase(mit);
      if (evicted) evicted->push_back(k);
      ++evictions_;
      return true;
    }
    has_no_evict_frame_ = true;
    no_evict_frame_ = frames_done;
    return false;
  }

  Entry* place(uint64_t key, uint32_t vertex_count, uint32_t index_count, double origin_x, double origin_z,
               uint64_t generation, uint64_t frames_done = ~0ull, std::vector<uint64_t>* evicted = nullptr) {
    if (Entry* have = acquire(key, generation)) return have;
    uint32_t v = vertices_.allocate(vertex_count);
    uint32_t i = indices_.allocate(index_count);
    while ((v == kNoSpace || i == kNoSpace) && evict_oldest(frames_done, evicted)) {
      if (v == kNoSpace) v = vertices_.allocate(vertex_count);
      if (i == kNoSpace) i = indices_.allocate(index_count);
    }
    if (v == kNoSpace || i == kNoSpace) {
      if (v != kNoSpace) vertices_.free(v, vertex_count);
      if (i != kNoSpace) indices_.free(i, index_count);
      return nullptr;
    }
    Entry e{};
    e.vertex_base = v;
    e.vertex_count = vertex_count;
    e.index_base = i;
    e.index_count = index_count;
    e.origin_x = origin_x;
    e.origin_z = origin_z;
    e.refs = 1;
    e.valid = false;
    e.last_used = generation;
    e.free_tag = 0;
    e.in_lru = false;
    auto [ins, ok] = map_.emplace(key, e);
    return &ins->second;
  }

  void release(uint64_t key, uint64_t tag = 0) {
    auto it = map_.find(key);
    if (it == map_.end() || it->second.refs == 0) return;
    Entry& e = it->second;
    --e.refs;
    e.free_tag = std::max(e.free_tag, tag);
    if (e.refs == 0) {
      if (!e.valid) {
        vertices_.free(e.vertex_base, e.vertex_count);
        indices_.free(e.index_base, e.index_count);
        map_.erase(it);
        return;
      }
      if (!e.in_lru) {
        unref_lru_.push_front(key);
        e.lru_it = unref_lru_.begin();
        e.in_lru = true;
      }
      if (has_no_evict_frame_ && e.free_tag <= no_evict_frame_) has_no_evict_frame_ = false;
    }
  }

  void evict_unreferenced(uint64_t frames_done = ~0ull, std::vector<uint64_t>* evicted = nullptr) {
    while (evict_oldest(frames_done, evicted)) {}
  }

  bool contains(uint64_t key) const { return map_.count(key) != 0; }
  const Entry* find(uint64_t key) const {
    auto it = map_.find(key);
    return it == map_.end() ? nullptr : &it->second;
  }
  size_t count() const { return map_.size(); }
  size_t unreferenced_count() const { return unref_lru_.size(); }
  bool has_inflight_unreferenced(uint64_t frames_done) const {
    for (uint64_t k : unref_lru_) {
      auto it = map_.find(k);
      if (it != map_.end() && it->second.refs == 0 && it->second.free_tag > frames_done) return true;
    }
    return false;
  }
  size_t referenced() const { return map_.size() >= unref_lru_.size() ? (map_.size() - unref_lru_.size()) : 0; }
  uint64_t vertex_used() const { return vertices_.used(); }
  uint64_t index_used() const { return indices_.used(); }
  uint32_t vertex_capacity() const { return vertices_.capacity(); }
  uint32_t index_capacity() const { return indices_.capacity(); }
  uint32_t vertex_largest_free() const { return vertices_.largest_free(); }
  uint32_t index_largest_free() const { return indices_.largest_free(); }
  size_t vertex_free_ranges() const { return vertices_.free_ranges(); }
  size_t index_free_ranges() const { return indices_.free_ranges(); }
  uint64_t evictions() const { return evictions_; }

 private:
  std::unordered_map<uint64_t, Entry> map_;
  std::list<uint64_t> unref_lru_;
  FreeList vertices_, indices_;
  uint64_t evictions_ = 0;
  bool has_no_evict_frame_ = false;
  uint64_t no_evict_frame_ = 0;
};

struct MirrorBandSchedule {
  uint32_t bands[3] = {0, 0, 0};
  uint32_t count = 0;
};

inline MirrorBandSchedule schedule_cockpit_mirror_bands(uint64_t frame_index, bool cockpit_camera,
                                                        bool virtual_mirror_active, bool mirror_valid) {
  MirrorBandSchedule s{};
  if (cockpit_camera) {
    if (!mirror_valid) {
      s.bands[0] = 0u;
      s.bands[1] = 1u;
      s.bands[2] = 2u;
      s.count = 3u;
    } else {
      s.bands[0] = 1u;
      s.bands[1] = (frame_index & 1ull) == 0ull ? 0u : 2u;
      s.count = 2u;
    }
  } else if (virtual_mirror_active) {
    s.bands[0] = 1u;
    s.count = 1u;
  }
  return s;
}

inline bool is_bumper_or_hood_camera(bool world_lit, bool cockpit_camera, bool draw_car, bool have_bounds,
                                     const std::array<float, 3>& bmin, const std::array<float, 3>& bmax,
                                     const float eye[3], const float vp[16]) {
  if (!world_lit || cockpit_camera || !have_bounds) return false;
  if (vp[11] > -0.35f) return false;
  const float half_w = std::max(0.95f, 0.5f * (bmax[0] - bmin[0]) + 0.15f);
  if (std::fabs(eye[0]) > half_w) return false;
  if (eye[1] < bmin[1] - 0.15f || eye[1] > bmax[1] + 0.55f) return false;
  if (!draw_car) {
    return eye[2] >= bmin[2] - 0.85f && eye[2] <= 0.25f;
  }
  return eye[2] >= bmin[2] - 0.25f && eye[2] <= std::min(0.25f, bmax[2] - 0.35f);
}

inline std::array<float, 2> split_rotor_heat_bias(float heat, float front_bias = 0.70f) {
  const float h = std::clamp(heat, 0.0f, 1.0f);
  const float fb = std::clamp(front_bias, 0.10f, 0.90f);
  const float rb = 1.0f - fb;
  const float peak = std::max(fb, rb);
  return {std::clamp(h * (fb / peak), 0.0f, 1.0f), std::clamp(h * (rb / peak), 0.0f, 1.0f)};
}

inline float eval_headlight_corner_damage(float corner_dmg, float legacy_front_dmg, bool has_corner_dmg, float time_sec,
                                          float phase_offset = 0.0f) {
  if (has_corner_dmg) {
    if (corner_dmg >= 0.45f) return 0.0f;
    if (corner_dmg > 0.24f) {
      const float t = time_sec + phase_offset;
      const float flicker = 0.5f + 0.5f * std::sin(t * 27.0f + std::sin(t * 7.0f) * 3.0f);
      const float alive = std::clamp(1.0f - (corner_dmg - 0.24f) / 0.21f, 0.12f, 1.0f);
      return alive * (0.48f + 0.52f * flicker);
    }
    return 1.0f;
  }
  if (legacy_front_dmg >= 0.88f) return 0.0f;
  if (legacy_front_dmg > 0.58f) {
    const float t = time_sec + phase_offset;
    const float flicker = 0.5f + 0.5f * std::sin(t * 27.0f + std::sin(t * 7.0f) * 3.0f);
    const float alive = std::clamp(1.0f - (legacy_front_dmg - 0.58f) / 0.30f, 0.08f, 1.0f);
    return alive * (0.45f + 0.55f * flicker);
  }
  return 1.0f;
}

struct DualHeadlightOrigins {
  std::array<float, 3> left{-0.62f, 0.70f, 1.95f};
  std::array<float, 3> right{0.62f, 0.70f, 1.95f};
  bool has_left_pts = false;
  bool has_right_pts = false;
};

inline DualHeadlightOrigins resolve_dual_headlight_origins(const float* pts_xyz, const uint8_t* pts_mask, size_t count,
                                                           const std::array<float, 3>& fallback_origin) {
  DualHeadlightOrigins out{};
  double sum_l[3] = {0.0, 0.0, 0.0};
  double sum_r[3] = {0.0, 0.0, 0.0};
  int cnt_l = 0, cnt_r = 0;
  for (size_t i = 0; i < count; ++i) {
    if ((pts_mask[i] & 0x01u) == 0u) continue;
    const float px = pts_xyz[i * 3 + 0];
    const float py = pts_xyz[i * 3 + 1];
    const float pz = pts_xyz[i * 3 + 2];
    if (pz < 0.5f) continue;
    if (px < -0.05f) {
      sum_l[0] += px;
      sum_l[1] += py;
      sum_l[2] += pz;
      ++cnt_l;
    } else if (px > 0.05f) {
      sum_r[0] += px;
      sum_r[1] += py;
      sum_r[2] += pz;
      ++cnt_r;
    }
  }
  if (cnt_l > 0) {
    out.left = {float(sum_l[0] / cnt_l), float(sum_l[1] / cnt_l), float(sum_l[2] / cnt_l)};
    out.has_left_pts = true;
  }
  if (cnt_r > 0) {
    out.right = {float(sum_r[0] / cnt_r), float(sum_r[1] / cnt_r), float(sum_r[2] / cnt_r)};
    out.has_right_pts = true;
  }
  if (out.has_left_pts && !out.has_right_pts) {
    out.right = {-out.left[0], out.left[1], out.left[2]};
  } else if (!out.has_left_pts && out.has_right_pts) {
    out.left = {-out.right[0], out.right[1], out.right[2]};
  } else if (!out.has_left_pts && !out.has_right_pts) {
    out.left = {fallback_origin[0] - 0.62f, fallback_origin[1], fallback_origin[2]};
    out.right = {fallback_origin[0] + 0.62f, fallback_origin[1], fallback_origin[2]};
  }
  return out;
}

struct PostScaleParams {
  float res_scale = 1.0f;
  float star_scale = 1.0f;
  float aspect = 16.0f / 9.0f;
};

inline PostScaleParams compute_post_scale(uint32_t width, uint32_t height) {
  PostScaleParams p{};
  const float w = float(std::max(1u, width));
  const float h = float(std::max(1u, height));
  p.res_scale = std::clamp(h / 720.0f, 0.5f, 6.0f);
  p.star_scale = std::clamp(h / 720.0f, 0.75f, 6.0f);
  p.aspect = std::clamp(w / h, 0.5f, 5.0f);
  return p;
}

}  // namespace carview
