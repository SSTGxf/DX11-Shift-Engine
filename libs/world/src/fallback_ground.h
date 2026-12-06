#pragma once

#include <cstdint>
#include <memory>
#include <mutex>
#include <unordered_set>
#include <vector>

#include "drive/mesh_ground.h"

namespace world::detail {

// Uses exact .fiz collision first, falling back to visual terrain ground only
// where the .fiz strip terminates (e.g. off-strip dirt yard east of Bugatti barn).
class FallbackGround final : public drive::Ground {
 public:
  FallbackGround(const drive::MeshGround* primary, std::unique_ptr<drive::MeshGround> fallback,
                 std::vector<uint8_t> unsafe_surfaces = {})
      : primary_(primary), fallback_(std::move(fallback)), unsafe_surfaces_(std::move(unsafe_surfaces)) {
    std::lock_guard<std::mutex> lock(registry_mutex());
    registry().insert(this);
  }

  ~FallbackGround() override {
    std::lock_guard<std::mutex> lock(registry_mutex());
    registry().erase(this);
  }

  static const FallbackGround* from(const drive::Ground* g) {
    std::lock_guard<std::mutex> lock(registry_mutex());
    return registry().count(g) ? static_cast<const FallbackGround*>(g) : nullptr;
  }

  const drive::MeshGround* primary() const { return primary_; }

  bool is_unsafe_surface(int surface) const {
    return surface >= 0 && size_t(surface) < unsafe_surfaces_.size() && unsafe_surfaces_[size_t(surface)] != 0;
  }

  bool raycast(const drive::Vec3& origin, const drive::Vec3& dir, double max_distance, drive::Hit& hit) const override {
    if (primary_ && primary_->raycast(origin, dir, max_distance, hit)) return true;
    // Only fall back for downward wheel/ground probes, never horizontal wall rays.
    if (fallback_ && dir.y < -0.5 && fallback_->raycast(origin, dir, max_distance, hit)) {
      if (hit.surface < 0) hit.surface = 1;  // Dirt
      return true;
    }
    return false;
  }

  void sphere_contacts(const drive::Vec3& inside, const drive::SphereQuery* spheres, int n,
                       drive::SphereHit* hits) const override {
    if (primary_) {
      primary_->sphere_contacts(inside, spheres, n, hits);
    } else {
      for (int i = 0; i < n; ++i) hits[i] = {};
    }
    if (!fallback_ || n <= 0) return;
    if (primary_) {
      for (int i = 0; i < n; ++i) {
        if (hits[i].depth > 0.0) return;
      }
      drive::Hit gh;
      if (primary_->raycast({inside.x, inside.y + 2.5, inside.z}, {0.0, -1.0, 0.0}, 12.0, gh)) return;
    }
    constexpr int kStackCap = 32;
    drive::SphereQuery stack_q[kStackCap];
    int stack_idx[kStackCap];
    drive::SphereHit stack_h[kStackCap];
    std::vector<drive::SphereQuery> heap_q;
    std::vector<int> heap_idx;
    std::vector<drive::SphereHit> heap_h;
    int missed = 0;
    for (int i = 0; i < n; ++i) {
      if (hits[i].depth <= 0.0) ++missed;
    }
    if (missed <= 0) return;
    drive::SphereQuery* mq = stack_q;
    int* mi = stack_idx;
    drive::SphereHit* mh = stack_h;
    if (missed > kStackCap) {
      heap_q.resize(size_t(missed));
      heap_idx.resize(size_t(missed));
      heap_h.resize(size_t(missed));
      mq = heap_q.data();
      mi = heap_idx.data();
      mh = heap_h.data();
    }
    int k = 0;
    for (int i = 0; i < n; ++i) {
      if (hits[i].depth <= 0.0) {
        mq[k] = spheres[i];
        mi[k] = i;
        ++k;
      }
    }
    fallback_->sphere_contacts(inside, mq, missed, mh);
    for (int j = 0; j < missed; ++j) {
      // Off-strip fallback only provides floor-like ground support, never horizontal invisible walls.
      if (mh[j].depth > 0.0 && mh[j].normal.y >= 0.5) {
        if (mh[j].surface < 0) mh[j].surface = 1;  // Dirt
        hits[mi[j]] = mh[j];
      }
    }
  }

 private:
  static std::mutex& registry_mutex() {
    static std::mutex m;
    return m;
  }
  static std::unordered_set<const drive::Ground*>& registry() {
    static std::unordered_set<const drive::Ground*> s;
    return s;
  }

  const drive::MeshGround* primary_ = nullptr;
  std::unique_ptr<drive::MeshGround> fallback_;
  std::vector<uint8_t> unsafe_surfaces_;
};

}  // namespace world::detail
