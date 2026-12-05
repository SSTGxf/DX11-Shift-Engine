// SDL3 live multi-title audio host for FH2, FM3, FH1, and FM4 (FH2-17, FH2-18,
// FM3-23, FM3-24). Discovers loose XMA (FM3/FM4) or MP3/radio bank (FH2/FH1)
// music from the layered VFS, lazily decodes tracks on the main thread, and
// feeds LiveMultiTitleMixer through a zero-allocation SDL3 playback callback.
#pragma once

#include <SDL3/SDL.h>

#include <cstddef>
#include <filesystem>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "audio/fsb4.h"
#include "audio/live_multi_title_mixer.h"
#include "audio/multi_title_audio.h"
#include "shift/vfs/vfs.h"

namespace carview {

class MultiGameAudioHost {
 public:
  static constexpr int kSampleRate = 48000;

  MultiGameAudioHost() = default;
  ~MultiGameAudioHost();

  MultiGameAudioHost(const MultiGameAudioHost&) = delete;
  MultiGameAudioHost& operator=(const MultiGameAudioHost&) = delete;

  bool init(const shift::vfs::VirtualFileSystem& vfs,
            std::string_view game_id,
            bool start_muted,
            bool headless,
            std::string* error = nullptr);

  void update(const audio::LiveAudioTelemetry& tel, float dt);

  bool load_car_engine_bank(std::string_view car_media_name, double redline_rpm = 7500.0);
  bool using_real_xma_engine() const;
  std::string active_engine_bank_name() const;
  size_t loaded_engine_loops() const;
  bool render_wav_capture(const std::filesystem::path& wav_path,
                          std::span<const audio::LiveAudioTelemetry> frames,
                          double frame_dt_s,
                          audio::MultiTitleAudioStats* out_stats = nullptr,
                          std::string* error = nullptr);

  void next_station();
  void prev_station();
  void next_track();
  void prev_track();
  void toggle_mute();

  bool muted() const;
  bool device_active() const;
  std::string now_playing_label() const;
  std::string active_vo_subtitle() const;
  size_t discovered_track_count() const;

  audio::LiveMultiTitleMixer& mixer() { return mixer_; }
  const audio::LiveMultiTitleMixer& mixer() const { return mixer_; }
  audio::MultiTitleVoDirector& vo_director() { return vo_director_; }
  const audio::AudioTitleProfile& profile() const { return profile_; }

  void shutdown();

 private:
  enum class TrackFormat : uint8_t {
    kNone = 0,
    kLooseXma,
    kMp3,
    kFsb4Subsound,
    kBankMetadata,
  };

  struct DiscoveredTrack {
    audio::MusicTrackEntry meta;
    TrackFormat format = TrackFormat::kNone;
    int fsb_subsound_index = -1;
    bool decode_attempted = false;
    std::shared_ptr<const std::vector<float>> decoded_pcm;
    int decoded_rate = kSampleRate;
  };

  static void SDLCALL sdl_audio_callback(void* userdata,
                                         SDL_AudioStream* stream,
                                         int additional_amount,
                                         int total_amount);

  void discover_music_tracks(const shift::vfs::VirtualFileSystem& vfs);
  void activate_track(size_t index);
  void ensure_track_decoded(DiscoveredTrack& track);
  bool ensure_radio_fsb_headers_loaded(std::string_view fsb_vpath);
  void enqueue_station_switch_vo(std::string_view station);

  audio::AudioTitleProfile profile_{};
  audio::LiveMultiTitleMixer mixer_;
  audio::MultiTitleMusicDirector music_director_;
  audio::MultiTitleVoDirector vo_director_;

  const shift::vfs::VirtualFileSystem* vfs_ = nullptr;
  SDL_AudioStream* stream_ = nullptr;
  bool sdl_audio_inited_by_us_ = false;
  bool device_active_ = false;
  bool headless_ = true;

  std::vector<DiscoveredTrack> tracks_;
  std::vector<std::string> stations_;
  size_t current_track_index_ = 0;
  size_t current_station_index_ = 0;

  int prev_gear_ = 1;
  double prev_collision_ = 0.0;
  std::string last_vo_cue_id_;

  std::shared_ptr<const audio::EngineSampleBank> engine_bank_;
  size_t loaded_engine_loops_ = 0;

  // Lazily parsed FH2 radio_music.fsb header index + radio_vo_en.lst DJ stingers.
  std::string cached_radio_fsb_vpath_;
  uint64_t cached_radio_fsb_size_ = 0;
  std::vector<audio::FsbSample> cached_radio_fsb_samples_;
  bool radio_fsb_headers_loaded_ = false;
  std::vector<audio::Fh2RadioLstEntry> radio_vo_cues_;
  size_t radio_vo_rr_cursor_ = 0;
};

}  // namespace carview
