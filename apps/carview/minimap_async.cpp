#include "minimap_async.h"

#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>

namespace carview {

namespace {

struct MinimapJob {
  const void* owner = nullptr;
  const MapView* view = nullptr;
  MapScene scene;
  freeroam::Progress progress_copy;
  bool has_progress = false;
  int req_px = 184;
  int display_px = 184;
};

struct MinimapOwnerState {
  bool in_flight = false;
  bool has_ready = false;
  HudImage ready_img;
  int ready_display_px = 0;
};

class AsyncMinimapPool {
 public:
  ~AsyncMinimapPool() {
    {
      std::lock_guard<std::mutex> lock(mu_);
      stop_ = true;
    }
    cv_.notify_all();
    if (worker_.joinable()) worker_.join();
  }

  bool poll(const void* owner, HudImage& out_img, int& out_display_px) {
    std::lock_guard<std::mutex> lock(mu_);
    auto it = owners_.find(owner);
    if (it == owners_.end() || !it->second.has_ready) return false;
    out_img = std::move(it->second.ready_img);
    out_display_px = it->second.ready_display_px;
    it->second.has_ready = false;
    return true;
  }

  bool busy(const void* owner) {
    std::lock_guard<std::mutex> lock(mu_);
    auto it = owners_.find(owner);
    return it != owners_.end() && it->second.in_flight;
  }

  void submit(MinimapJob job) {
    std::lock_guard<std::mutex> lock(mu_);
    ensure_worker_locked();
    auto& st = owners_[job.owner];
    if (st.in_flight) return;
    st.in_flight = true;
    pending_ = std::make_unique<MinimapJob>(std::move(job));
    cv_.notify_one();
  }

  void stop_owner(const void* owner) {
    std::unique_lock<std::mutex> lock(mu_);
    if (pending_ && pending_->owner == owner) {
      pending_.reset();
      if (auto it = owners_.find(owner); it != owners_.end()) it->second.in_flight = false;
    }
    done_cv_.wait(lock, [&]() {
      auto it = owners_.find(owner);
      return it == owners_.end() || !it->second.in_flight;
    });
    owners_.erase(owner);
  }

 private:
  void ensure_worker_locked() {
    if (worker_.joinable()) return;
    worker_ = std::thread([this]() { run_loop(); });
  }

  void run_loop() {
    for (;;) {
      std::unique_ptr<MinimapJob> job;
      {
        std::unique_lock<std::mutex> lock(mu_);
        cv_.wait(lock, [this]() { return stop_ || pending_ != nullptr; });
        if (stop_ && !pending_) return;
        job = std::move(pending_);
      }
      if (!job) continue;
      if (job->has_progress) job->scene.progress = &job->progress_copy;
      HudImage img = job->view ? job->view->minimap(job->scene, job->req_px) : HudImage{};
      {
        std::lock_guard<std::mutex> lock(mu_);
        if (auto it = owners_.find(job->owner); it != owners_.end()) {
          it->second.ready_img = std::move(img);
          it->second.ready_display_px = job->display_px;
          it->second.has_ready = true;
          it->second.in_flight = false;
        }
      }
      done_cv_.notify_all();
    }
  }

  std::mutex mu_;
  std::condition_variable cv_;
  std::condition_variable done_cv_;
  std::thread worker_;
  std::unique_ptr<MinimapJob> pending_;
  std::unordered_map<const void*, MinimapOwnerState> owners_;
  bool stop_ = false;
};

AsyncMinimapPool& pool() {
  static AsyncMinimapPool p;
  return p;
}

}  // namespace

bool poll_async_minimap(const void* owner_key, HudImage& out_img, int& out_display_px) {
  return pool().poll(owner_key, out_img, out_display_px);
}

bool async_minimap_busy(const void* owner_key) {
  return pool().busy(owner_key);
}

void submit_async_minimap(const void* owner_key, const MapView* view, MapScene scene, int req_px, int display_px) {
  MinimapJob job;
  job.owner = owner_key;
  job.view = view;
  if (scene.progress) {
    job.progress_copy = *scene.progress;
    job.has_progress = true;
    scene.progress = nullptr;
  }
  if (scene.road_discovery && scene.road_discovery->ready()) {
    scene.discovered_words = scene.road_discovery->words();
    scene.road_discovery = nullptr;
  }
  job.scene = std::move(scene);
  job.req_px = req_px;
  job.display_px = display_px;
  pool().submit(std::move(job));
}

void stop_async_minimap(const void* owner_key) {
  pool().stop_owner(owner_key);
}

}  // namespace carview
