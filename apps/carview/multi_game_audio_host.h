// SDL3 live multi-title audio host for FH2, FM3, FH1, and FM4 (FH2-17, FH2-18,
// FM3-23, FM3-24). Discovers loose XMA (FM3/FM4) or MP3/radio bank (FH2/FH1)
// music from the layered VFS, lazily decodes tracks on the main thread, and
// feeds LiveMultiTitleMixer through a zero-allocation SDL3 playback callback.
#pragma once

#include <algorithm>
#include <atomic>
#include <cctype>
#include <string>
#include <string_view>
#include <vector>

#include "shift/core/string_utils.h"

namespace carview {

namespace detail {

inline bool audio_host_ends_with(std::string_view s, std::string_view suffix) {
  return s.size() >= suffix.size() && s.substr(s.size() - suffix.size()) == suffix;
}

inline bool audio_host_is_all_digits(std::string_view s) {
  if (s.empty()) return false;
  for (char c : s) {
    if (!std::isdigit(static_cast<unsigned char>(c))) return false;
  }
  return true;
}

inline std::vector<std::string> audio_host_tokenize(std::string_view text) {
  std::vector<std::string> tokens;
  std::string cur;
  for (char raw_c : text) {
    const unsigned char uc = static_cast<unsigned char>(raw_c);
    if (std::isalnum(uc)) {
      cur.push_back(static_cast<char>(std::tolower(uc)));
    } else if (!cur.empty()) {
      if (cur.size() >= 2u) tokens.push_back(cur);
      cur.clear();
    }
  }
  if (cur.size() >= 2u) tokens.push_back(cur);
  return tokens;
}

struct Fh2EngineBankSignature {
  bool valid = false;
  bool is_traffic = false;
  int cylinders = 0;
  bool is_rotary = false;
  char aspiration = 'N';
  int variant_bonus = 0;
  std::string bank_code;
};

inline Fh2EngineBankSignature parse_fh2_engine_bank_signature(std::string_view low_vpath) {
  Fh2EngineBankSignature sig{};
  const size_t slash = low_vpath.find_last_of("/\\");
  std::string_view fname = (slash == std::string_view::npos) ? low_vpath : low_vpath.substr(slash + 1u);
  if (const size_t sep = fname.rfind("::"); sep != std::string_view::npos) {
    fname = fname.substr(sep + 2u);
  }

  sig.is_traffic = (fname.rfind("traffic_", 0) == 0u) ||
                   (low_vpath.find("/traffic/") != std::string_view::npos) ||
                   (low_vpath.find("\\traffic\\") != std::string_view::npos) ||
                   (low_vpath.find("_traffic_") != std::string_view::npos);

  std::string_view stem = fname;
  if (const size_t dot = stem.find_last_of('.'); dot != std::string_view::npos) {
    stem = stem.substr(0, dot);
  }

  std::string_view work = stem;
  if (work.rfind("traffic_", 0) == 0u) {
    work = work.substr(8u);
  }

  if (audio_host_ends_with(work, "_engamb")) {
    sig.variant_bonus = 45;
    work = work.substr(0, work.size() - 7u);
  } else if (audio_host_ends_with(work, "_exh")) {
    sig.variant_bonus = 40;
    work = work.substr(0, work.size() - 4u);
  } else if (audio_host_ends_with(work, "_int")) {
    sig.variant_bonus = 15;
    work = work.substr(0, work.size() - 4u);
  }

  // Parse ForzaTech engine signature prefix: <digits>[r]<n|t|s>[tier][_...]
  size_t pos = 0u;
  while (pos < work.size() && std::isdigit(static_cast<unsigned char>(work[pos]))) {
    ++pos;
  }
  if (pos >= 1u && pos <= 2u) {
    int cyl = 0;
    for (size_t i = 0u; i < pos; ++i) {
      cyl = cyl * 10 + (work[i] - '0');
    }
    bool rotary = false;
    size_t p = pos;
    if (p < work.size() && work[p] == 'r') {
      rotary = true;
      ++p;
    }
    if (cyl >= 1 && cyl <= 16 && p < work.size() &&
        (work[p] == 'n' || work[p] == 't' || work[p] == 's')) {
      const char asp = static_cast<char>(std::toupper(static_cast<unsigned char>(work[p])));
      ++p;
      size_t tier_digits = 0u;
      while (tier_digits < 2u && p < work.size() && std::isdigit(static_cast<unsigned char>(work[p]))) {
        ++p;
        ++tier_digits;
      }
      if (p == work.size() || work[p] == '_' || work[p] == '-') {
        sig.valid = true;
        sig.cylinders = cyl;
        sig.is_rotary = rotary;
        sig.aspiration = asp;
        if (p < work.size() && (work[p] == '_' || work[p] == '-')) {
          sig.bank_code = std::string(work.substr(p + 1u));
        }
        return sig;
      }
    }
  }

  sig.bank_code = std::string(work);
  return sig;
}

}  // namespace detail

inline int score_fh2_engine_bank_candidate(std::string_view candidate_vpath,
                                           std::string_view car_media_name,
                                           int cylinder_count,
                                           char aspiration_code,
                                           bool is_rotary) {
  const std::string low = shift::core::lower_ascii(candidate_vpath);
  const auto sig = detail::parse_fh2_engine_bank_signature(low);
  const std::string low_car = shift::core::lower_ascii(car_media_name);

  int score = 10;

  // Path & bank role scoring.
  if (low.find("/cars/engines/") != std::string::npos || low.find("cars/engines/") != std::string::npos) {
    score += 220;
  } else if (low.find("/cars/exhnoise/") != std::string::npos || low.find("cars/exhnoise/") != std::string::npos) {
    score += 140;
  } else if (low.find("/cars/") != std::string::npos || low.find("/engines/") != std::string::npos ||
             low.find("/vehicles/") != std::string::npos) {
    score += 25;
  }
  if (low.find("/superchargers/") != std::string::npos || low.find("/turbo/") != std::string::npos ||
      low.find("/gearbox/") != std::string::npos || low.find("/transmission/") != std::string::npos) {
    score -= 120;
  }

  // Prefer player _EngAmb (+45) and _Exh (+40) over _Int (+15), penalize Traffic_ (-400).
  score += sig.variant_bonus;
  if (sig.is_traffic && low_car.rfind("traffic", 0) != 0u) {
    score -= 400;
  }

  // Exact ForzaTech engine signature scoring (<Cyl>[R]<N|T|S>).
  char target_asp = static_cast<char>(std::toupper(static_cast<unsigned char>(aspiration_code)));
  if (target_asp != 'N' && target_asp != 'T' && target_asp != 'S') {
    target_asp = 'N';
  }
  if (cylinder_count > 0) {
    if (sig.valid) {
      if (sig.cylinders == cylinder_count && sig.is_rotary == is_rotary) {
        score += (sig.aspiration == target_asp) ? 600 : 220;
      } else {
        score -= 250;
      }
    } else {
      // Fallback for non-prefixed legacy banks (e.g. FM3/FM4/FH1 names with v8/v10/v12/i4/rotary).
      int inferred_cyl = 0;
      bool inferred_rotary = false;
      if (low.find("rotary") != std::string::npos) {
        inferred_rotary = true;
        inferred_cyl = 2;
      } else if (low.find("v12") != std::string::npos) {
        inferred_cyl = 12;
      } else if (low.find("v10") != std::string::npos) {
        inferred_cyl = 10;
      } else if (low.find("v8") != std::string::npos) {
        inferred_cyl = 8;
      } else if (low.find("v6") != std::string::npos || low.find("i6") != std::string::npos ||
                 low.find("flat6") != std::string::npos) {
        inferred_cyl = 6;
      } else if (low.find("i4") != std::string::npos || low.find("flat4") != std::string::npos) {
        inferred_cyl = 4;
      }
      if (inferred_cyl > 0) {
        if (inferred_cyl == cylinder_count && inferred_rotary == is_rotary) {
          score += 300;
        } else {
          score -= 150;
        }
      }
    }
  }

  // Legacy generic keyword boost for non-prefixed banks (does not bias between prefixed FH2 banks).
  if (!sig.valid) {
    static constexpr const char* kEngineKeywords[] = {
        "engine", "eng_", "exhaust", "car",  "veh",   "lmp",    "v8",    "v10",
        "v12",    "i4",   "i6",      "flat6", "muscle", "exotic", "race",
    };
    int kw_hits = 0;
    for (const char* kw : kEngineKeywords) {
      if (low.find(kw) != std::string::npos) ++kw_hits;
    }
    if (kw_hits > 0) {
      score += 140 + std::min(kw_hits - 1, 3) * 35;
    }
  }

  // Car / make / engine-code affinity bonus (+150..+350, plus +1000 for exact full media-name match).
  if (!low_car.empty()) {
    if (low_car.size() >= 4u && low.find(low_car) != std::string::npos) {
      score += 1000;
    }

    const auto car_tokens = detail::audio_host_tokenize(low_car);
    const std::string_view code_view = sig.bank_code;
    const auto bank_tokens = detail::audio_host_tokenize(code_view);
    int affinity = 0;

    for (const auto& tok : car_tokens) {
      if (tok == "car" || tok == "veh" || tok == "the" || tok == "forza") continue;
      if (detail::audio_host_is_all_digits(tok)) {
        if (tok.size() == 4u && low.find(tok) != std::string::npos) {
          score += 40;  // 4-digit model year match
        } else if (tok.size() == 3u && code_view.find(tok) != std::string_view::npos) {
          // 3-digit model number (e.g. 430, 458, 575, 250, 355, 360, 365, 599, 911).
          affinity = std::max(affinity, 300);
        }
        continue;
      }

      if (code_view == tok) {
        affinity = std::max(affinity, 350);
        continue;
      }

      bool exact_bank_tok = false;
      for (const auto& bt : bank_tokens) {
        if (bt == tok) {
          exact_bank_tok = true;
          break;
        }
      }
      if (exact_bank_tok) {
        affinity = std::max(affinity, 320);
        continue;
      }

      if (tok.size() >= 3u && code_view.find(tok) != std::string_view::npos) {
        affinity = std::max(affinity, 260);
      } else {
        // Reverse match: bank engine token inside a composite car token (e.g. "sti" in "imprezasti", "m5" in "e60m5").
        for (const auto& bt : bank_tokens) {
          if (bt.size() >= 3u && !detail::audio_host_is_all_digits(bt) &&
              bt != "v2" && bt != "v8" && bt != "v10" && bt != "v12" &&
              bt != "eng" && bt != "exh" && bt != "int" && bt != "amb" &&
              tok.find(bt) != std::string::npos) {
            affinity = std::max(affinity, 240);
          }
        }
      }
    }

    score += affinity;
  }

  return score;
}

}  // namespace carview

#if !defined(CARVIEW_AUDIO_HOST_SCORING_ONLY) && __has_include(<SDL3/SDL.h>) && __has_include("shift/vfs/vfs.h")

#include <SDL3/SDL.h>

#include <filesystem>
#include <memory>
#include <span>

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

  bool load_car_engine_bank(std::string_view car_media_name, double redline_rpm = 7500.0,
                            int cylinder_count = 0, char aspiration_code = 'N', bool is_rotary = false);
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

  using FmvAudioFn = void (*)(void* ctx, float* out_stereo, int frames);
  void set_fmv_audio(FmvAudioFn fn, void* ctx);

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
  std::atomic<FmvAudioFn> fmv_audio_fn_{nullptr};
  std::atomic<void*> fmv_audio_ctx_{nullptr};
};

}  // namespace carview

#endif  // !CARVIEW_AUDIO_HOST_SCORING_ONLY && SDL3 && shift_vfs
