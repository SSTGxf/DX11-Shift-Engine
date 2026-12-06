#include "fh2_audio_bridge.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>

#include "multi_game_asset_audit.h"
#include "multi_game_audio_host.h"
#include "shift/catalog/racing_catalog.h"
#include "shift/core/string_utils.h"

namespace carview {
namespace {

std::atomic<Fh2LiveAudioBridge*> g_active_bridge{nullptr};
std::atomic<const MultiGameAudioHost*> g_active_host{nullptr};

}  // namespace

Fh2LiveAudioBridge::~Fh2LiveAudioBridge() {
  detach();
}

bool Fh2LiveAudioBridge::attach_fh2(MultiGameAudioHost* host, const std::filesystem::path& disc_root,
                                    const std::filesystem::path& cache_dir, const std::string& car_media,
                                    const shift::games::fh2::Fh2ActiveCarUpgrades& upgrades, double idle_rpm,
                                    double redline_rpm, const drive::Vec3& spawn_pos, bool wait_for_sfx_decode,
                                    std::string* note) {
  detach();
  auto eng = std::make_unique<shift::games::fh2::Fh2LiveAudioEngine>();
  if (!eng->open(disc_root, cache_dir, car_media, upgrades, idle_rpm, redline_rpm, spawn_pos, wait_for_sfx_decode,
                 note)) {
    return false;
  }
  host_ = host;
  engine_ = std::move(eng);
  g_active_host.store(host, std::memory_order_release);
  g_active_bridge.store(this, std::memory_order_release);
  return true;
}

void Fh2LiveAudioBridge::attach_tap_only(MultiGameAudioHost* host, const std::filesystem::path& wav_path,
                                         double max_seconds) {
  if (host_ && host_ != host) detach();
  host_ = host;
  generic_tap_enabled_.store(false, std::memory_order_release);
  generic_tap_path_ = wav_path;
  const double clamped_s = std::clamp(max_seconds, 1.0, 180.0);
  generic_tap_cap_frames_ = static_cast<size_t>(clamped_s * 48000.0);
  generic_tap_pcm_.assign(generic_tap_cap_frames_ * 2u, 0.0f);
  generic_tap_frames_.store(0u, std::memory_order_release);
  generic_tap_enabled_.store(!wav_path.empty(), std::memory_order_release);
  g_active_host.store(host, std::memory_order_release);
  g_active_bridge.store(this, std::memory_order_release);
}

void Fh2LiveAudioBridge::enable_pcm_tap(const std::filesystem::path& wav_path, double max_seconds,
                                        bool include_preroll) {
  if (engine_) {
    engine_->enable_pcm_tap(wav_path, max_seconds, include_preroll);
  } else if (host_) {
    attach_tap_only(host_, wav_path, max_seconds);
  }
}

bool Fh2LiveAudioBridge::flush_pcm_tap(std::string* summary) {
  if (engine_ && engine_->pcm_tap_enabled()) {
    return engine_->flush_pcm_tap(summary);
  }
  if (!generic_tap_enabled_.load(std::memory_order_acquire)) return false;
  generic_tap_enabled_.store(false, std::memory_order_release);
  const size_t n = std::min(generic_tap_frames_.load(std::memory_order_acquire), generic_tap_cap_frames_);
  if (n == 0u || generic_tap_path_.empty()) return false;
  const bool ok = shift::games::fh2::write_fh2_pcm16_stereo_wav(generic_tap_path_, 48000, generic_tap_pcm_.data(), n);
  if (ok && summary) {
    char buf[192];
    std::snprintf(buf, sizeof(buf), "live-audio-tap: wrote %s (%zu frames, %.3fs @ 48000 Hz, source=live_sdl_tap)",
                  generic_tap_path_.string().c_str(), n, double(n) / 48000.0);
    *summary = buf;
  }
  return ok;
}

bool Fh2LiveAudioBridge::swap_car(const std::string& car_media, const shift::games::fh2::Fh2ActiveCarUpgrades& upgrades,
                                  double idle_rpm, double redline_rpm, std::string* note) {
  if (!engine_) return false;
  return engine_->swap_car(car_media, upgrades, idle_rpm, redline_rpm, note);
}

void Fh2LiveAudioBridge::push_vehicle(const drive::Vehicle& vehicle, bool muted, bool vo_ducking) {
  if (!engine_ || !engine_->active()) return;
  engine_->set_muted(muted);
  engine_->set_music_duck_gain(vo_ducking ? audio::LiveMultiTitleMixer::kVoDuckGainLinear : 1.0f);
  engine_->push_vehicle(vehicle);
}

void Fh2LiveAudioBridge::sync_music_pcm(std::shared_ptr<const std::vector<float>> stereo_pcm, int src_rate) {
  if (!engine_) return;
  engine_->set_music_pcm(std::move(stereo_pcm), src_rate);
}

void Fh2LiveAudioBridge::set_music_gain(float gain) {
  if (!engine_) return;
  engine_->set_music_gain(gain);
}

void Fh2LiveAudioBridge::step_offline_frames(size_t frames) {
  if (!engine_ || !engine_->active() || frames == 0u) return;
  if (offline_scratch_.size() < frames * 2u) {
    offline_scratch_.resize(frames * 2u, 0.0f);
  }
  engine_->render_stereo_block(offline_scratch_.data(), frames);
}

void Fh2LiveAudioBridge::detach() {
  if (g_active_bridge.load(std::memory_order_acquire) == this) {
    g_active_bridge.store(nullptr, std::memory_order_release);
    g_active_host.store(nullptr, std::memory_order_release);
  }
  generic_tap_enabled_.store(false, std::memory_order_release);
  if (engine_) {
    engine_->shutdown();
    engine_.reset();
  }
  host_ = nullptr;
}

bool render_multi_game_live_audio_block(MultiGameAudioHost* host, float* out_stereo, size_t frames) {
  Fh2LiveAudioBridge* bridge = g_active_bridge.load(std::memory_order_acquire);
  if (!bridge || g_active_host.load(std::memory_order_acquire) != host) return false;
  if (!bridge->engine_ || !bridge->engine_->active()) return false;
  bridge->engine_->render_stereo_block(out_stereo, frames);
  return true;
}

void record_multi_game_generic_tap(MultiGameAudioHost* host, const float* stereo, size_t frames) {
  Fh2LiveAudioBridge* bridge = g_active_bridge.load(std::memory_order_acquire);
  if (!bridge || g_active_host.load(std::memory_order_acquire) != host) return;
  if (!bridge->generic_tap_enabled_.load(std::memory_order_acquire)) return;
  const size_t cur = bridge->generic_tap_frames_.load(std::memory_order_relaxed);
  if (cur >= bridge->generic_tap_cap_frames_) return;
  const size_t avail = std::min(frames, bridge->generic_tap_cap_frames_ - cur);
  std::memcpy(bridge->generic_tap_pcm_.data() + cur * 2u, stereo, avail * 2u * sizeof(float));
  bridge->generic_tap_frames_.store(cur + avail, std::memory_order_release);
}

void notify_multi_game_radio_pcm(const MultiGameAudioHost* host, std::shared_ptr<const std::vector<float>> stereo_pcm,
                                 int src_rate) {
  Fh2LiveAudioBridge* bridge = g_active_bridge.load(std::memory_order_acquire);
  if (!bridge || g_active_host.load(std::memory_order_acquire) != host) return;
  bridge->sync_music_pcm(std::move(stereo_pcm), src_rate);
}

Fh2LiveAudioBridge* active_fh2_audio_bridge() {
  return g_active_bridge.load(std::memory_order_acquire);
}

void configure_multi_game_audio_bridge(Fh2LiveAudioBridge& bridge, MultiGameAudioHost& audio_host,
                                       const std::filesystem::path& game_root, const std::filesystem::path& sound_dir,
                                       const std::filesystem::path& audio_tap_path, std::string_view game_id,
                                       std::string_view badge, const std::string& car_media,
                                       const shift::games::fh2::Fh2ActiveCarUpgrades& upgrades,
                                       const drive::Vehicle* player_vehicle, bool headless, bool start_muted) {
  if (game_id == "fh2" && !game_root.empty() && !car_media.empty()) {
    const double idle_rpm = player_vehicle ? player_vehicle->params().idle_rpm : 850.0;
    const double redline_rpm = player_vehicle ? player_vehicle->params().redline_rpm : 7500.0;
    const drive::Vec3 pos = player_vehicle ? player_vehicle->position() : drive::Vec3{};
    std::string note;
    if (bridge.attach_fh2(&audio_host, game_root, sound_dir, car_media, upgrades, idle_rpm, redline_rpm, pos,
                          /*wait_for_sfx_decode=*/headless, &note)) {
      bridge.engine()->set_muted(start_muted);
      std::printf("[%.*s] %s\n", int(badge.size()), badge.data(), note.c_str());
    } else if (!note.empty()) {
      std::fprintf(stderr, "[%.*s] fh2-live-audio fallback: %s\n", int(badge.size()), badge.data(), note.c_str());
    }
  }
  if (!audio_tap_path.empty()) {
    bridge.enable_pcm_tap(audio_tap_path, 90.0, /*include_preroll=*/false);
    if (!bridge.fh2_active()) {
      bridge.attach_tap_only(&audio_host, audio_tap_path, 90.0);
    }
  }
}

bool load_multi_game_car_engine_audio(Fh2LiveAudioBridge& bridge, MultiGameAudioHost& audio_host,
                                      const shift::catalog::IRacingCatalog* catalog, std::string_view media_name,
                                      double idle_rpm, double redline_rpm,
                                      const shift::games::fh2::Fh2ActiveCarUpgrades& upgrades) {
  int cyl = 0;
  char asp = 'N';
  bool rot = false;
  if (catalog && !media_name.empty()) {
    std::string lk(media_name);
    if (shift::core::iends_with_ascii(lk, "_slod") && lk.size() > 5u) lk.resize(lk.size() - 5u);
    if (const auto* c = catalog->find_car_by_media(lk)) {
      cyl = static_cast<int>(c->cylinder_count);
      if (c->aspiration_code != '\0') asp = c->aspiration_code;
      rot = c->is_rotary;
    }
  }
  if (bridge.fh2_active()) {
    (void)bridge.swap_car(std::string(media_name), upgrades, idle_rpm, redline_rpm, nullptr);
  }
  return audio_host.load_car_engine_bank(media_name, redline_rpm, cyl, asp, rot);
}

void shutdown_multi_game_audio_bridge(Fh2LiveAudioBridge& bridge, MultiGameAudioHost& audio_host,
                                      std::string_view badge, const std::filesystem::path& audit_out_path) {
  std::string tap_sum;
  if (bridge.flush_pcm_tap(&tap_sum)) {
    std::printf("[%.*s] %s\n", int(badge.size()), badge.data(), tap_sum.c_str());
  }
  if (!audit_out_path.empty()) {
    std::string aerr;
    (void)write_asset_audit_json(audit_out_path, active_multi_game_asset_audit(), aerr);
  }
  bridge.detach();
  audio_host.shutdown();
}

}  // namespace carview
