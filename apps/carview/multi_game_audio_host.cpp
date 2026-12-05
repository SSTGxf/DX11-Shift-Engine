#include "multi_game_audio_host.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <unordered_set>

#include "audio/fsb4.h"
#include "audio/xma_decode.h"

namespace carview {
namespace {

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

bool ends_with_ci(std::string_view s, std::string_view suffix) {
  if (s.size() < suffix.size()) return false;
  return lower_ascii(s.substr(s.size() - suffix.size())) == lower_ascii(suffix);
}

bool contains_ci(std::string_view haystack, std::string_view needle) {
  return lower_ascii(haystack).find(lower_ascii(needle)) != std::string::npos;
}

std::string stem_from_vpath(std::string_view vpath) {
  const size_t slash = vpath.find_last_of("/\\");
  std::string_view name = (slash == std::string_view::npos) ? vpath : vpath.substr(slash + 1u);
  const size_t dot = name.find_last_of('.');
  if (dot != std::string_view::npos) name = name.substr(0, dot);
  std::string out(name);
  for (char& c : out) {
    if (c == '_' || c == '-') c = ' ';
  }
  return out;
}

std::string infer_station_name(std::string_view game_id, std::string_view vpath) {
  const std::string low_game = lower_ascii(game_id);
  const std::string low = lower_ascii(vpath);
  if (low_game == "fm3") return "FM3 Soundtrack";
  if (low_game == "fm4") return "FM4 Soundtrack";
  if (low.find("pulse") != std::string::npos) return "Horizon Pulse";
  if (low.find("bass") != std::string::npos) return "Horizon Bass Arena";
  if (low.find("xs") != std::string::npos) return "Horizon XS";
  if (low.find("hospital") != std::string::npos) return "Hospital Records";
  if (low.find("ninja") != std::string::npos) return "Ninja Tune";
  if (low.find("innovative") != std::string::npos) return "Innovative Leisure";
  if (low.find("levante") != std::string::npos) return "Levante FM";
  if (low.find("rock") != std::string::npos) return "Horizon Rocks";

  // Check if the parent directory under music/ or radio/ names a station.
  const size_t slash = vpath.find_last_of('/');
  if (slash != std::string_view::npos && slash > 0u) {
    const size_t prev_slash = vpath.find_last_of('/', slash - 1u);
    const std::string_view parent =
        (prev_slash == std::string_view::npos) ? vpath.substr(0, slash) : vpath.substr(prev_slash + 1u, slash - prev_slash - 1u);
    const std::string low_parent = lower_ascii(parent);
    if (!low_parent.empty() && low_parent != "music" && low_parent != "radio" && low_parent != "audio" &&
        low_parent != "media") {
      std::string nice(parent);
      for (char& c : nice) {
        if (c == '_' || c == '-') c = ' ';
      }
      if (!nice.empty()) {
        nice[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(nice[0])));
      }
      return nice;
    }
  }
  return "Horizon Pulse";
}

std::vector<std::string> default_fallback_stations(std::string_view game_id) {
  const std::string id = lower_ascii(game_id);
  if (id == "fm3") return {"FM3 Soundtrack"};
  if (id == "fm4") return {"FM4 Soundtrack"};
  if (id == "fh2") {
    return {
        "Horizon Pulse",
        "Horizon Bass Arena",
        "Horizon XS",
        "Hospital Records",
        "Ninja Tune",
        "Levante FM",
    };
  }
  return {
      "Horizon Pulse",
      "Horizon Bass Arena",
      "Horizon Rocks",
  };
}

bool is_excluded_non_engine_bank(std::string_view vpath) {
  const std::string low = lower_ascii(vpath);
  static constexpr const char* kExcludedSubstrings[] = {
      "music",   "radio",    "voice",   "vo_",      "dialogue",
      "speech",  "menu",     "crowd",   "ambience", "frontend",
      "sfx_ui",  "narration", "announcer",
  };
  for (const char* kw : kExcludedSubstrings) {
    if (low.find(kw) != std::string::npos) return true;
  }

  // Check token-bounded "ui" so car names like "cruiser" are not excluded.
  const size_t slash = low.find_last_of("/\\");
  const std::string_view fname = (slash == std::string_view::npos) ? std::string_view(low)
                                                                   : std::string_view(low).substr(slash + 1u);
  if (low.find("/ui/") != std::string::npos || low.find("/ui_") != std::string::npos ||
      low.find("_ui_") != std::string::npos || low.find("_ui.") != std::string::npos ||
      fname == "ui.fsb" || fname.rfind("ui_", 0) == 0 || fname.rfind("ui-", 0) == 0) {
    return true;
  }
  return false;
}

std::vector<std::string> tokenize_identifier(std::string_view text) {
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

bool is_all_digits(std::string_view s) {
  if (s.empty()) return false;
  for (char c : s) {
    if (!std::isdigit(static_cast<unsigned char>(c))) return false;
  }
  return true;
}

int score_engine_bank_candidate(std::string_view candidate_label, std::string_view car_media_name) {
  const std::string low = lower_ascii(candidate_label);
  const size_t slash = low.find_last_of("/\\");
  const std::string_view fname = (slash == std::string_view::npos) ? std::string_view(low)
                                                                   : std::string_view(low).substr(slash + 1u);
  int score = 10;

  if (!car_media_name.empty()) {
    const std::string low_car = lower_ascii(car_media_name);
    if (low.find(low_car) != std::string::npos) {
      score += 1000;
    }
    const auto car_tokens = tokenize_identifier(low_car);
    static constexpr const char* kModelHints[] = {
        "arx",     "integra", "huracan", "r8",     "fer",   "por",
        "bmw",     "lam",     "aud",     "nis",    "sub",   "mit",
        "mcl",     "che",     "dod",     "viper",  "gtr",   "italia",
    };
    for (const auto& tok : car_tokens) {
      if (tok == "car" || tok == "veh" || tok == "the" || tok == "forza") continue;
      if (fname.find(tok) != std::string_view::npos || low.find(tok) != std::string::npos) {
        if (is_all_digits(tok) && tok.size() == 4u) {
          score += 40;  // model year match
        } else {
          score += 280;
          for (const char* hint : kModelHints) {
            if (tok.find(hint) != std::string::npos) {
              score += 120;
              break;
            }
          }
        }
      }
    }
  }

  static constexpr const char* kEngineKeywords[] = {
      "engine", "eng_", "exhaust", "car",  "veh",   "lmp",    "v8",    "v10",
      "v12",    "i4",   "i6",      "flat6", "muscle", "exotic", "race",
  };
  int kw_hits = 0;
  for (const char* kw : kEngineKeywords) {
    if (low.find(kw) != std::string::npos) {
      ++kw_hits;
    }
  }
  if (kw_hits > 0) {
    score += 140 + std::min(kw_hits - 1, 3) * 35;
  }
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
  return score;
}

float parse_nominal_rpm_from_name(std::string_view name) {
  const std::string low = lower_ascii(name);

  // Collect digit runs from the subsound name.
  std::vector<std::string> num_tokens;
  std::string cur;
  for (char c : low) {
    if (std::isdigit(static_cast<unsigned char>(c))) {
      cur.push_back(c);
    } else if (!cur.empty()) {
      num_tokens.push_back(cur);
      cur.clear();
    }
  }
  if (!cur.empty()) num_tokens.push_back(cur);

  // 1. Direct 4-5 digit RPM values (e.g. 3000, 4500, 10500).
  for (const auto& t : num_tokens) {
    if (t.size() == 4u || t.size() == 5u) {
      const int v = std::atoi(t.c_str());
      if (v >= 600 && v <= 18000) return static_cast<float>(v);
    }
  }

  // 2. Named RPM bands before generic short numeric suffixes.
  if (low.find("idle") != std::string::npos) return 950.0f;
  if (low.find("low") != std::string::npos) return 2200.0f;
  if (low.find("mid") != std::string::npos) return 4500.0f;
  if (low.find("high") != std::string::npos) return 6800.0f;

  // 3. Direct 3-digit RPM values (600..999).
  for (const auto& t : num_tokens) {
    if (t.size() == 3u) {
      const int v = std::atoi(t.c_str());
      if (v >= 600 && v <= 999) return static_cast<float>(v);
    }
  }

  // 4. Compact 2-digit RPM tokens (e.g. "04" -> 4000, "45" -> 4500).
  for (const auto& t : num_tokens) {
    if (t.size() == 2u) {
      const int v = std::atoi(t.c_str());
      if (v >= 1 && v <= 15) return static_cast<float>(v * 1000);
      if (v >= 16 && v <= 99) return static_cast<float>(v * 100);
    }
  }

  return 0.0f;
}

void assign_missing_rpms_and_sort(std::vector<audio::EngineSampleLoop>& loops, double redline_rpm) {
  if (loops.empty()) return;
  std::vector<size_t> missing_indices;
  for (size_t i = 0; i < loops.size(); ++i) {
    if (loops[i].nominal_rpm <= 0.0f) {
      missing_indices.push_back(i);
    }
  }
  const float min_rpm = 1200.0f;
  const float max_rpm = static_cast<float>(std::max(2400.0, redline_rpm * 0.96));
  const size_t mcount = missing_indices.size();
  for (size_t k = 0; k < mcount; ++k) {
    const float t = (mcount > 1u) ? (static_cast<float>(k) / static_cast<float>(mcount - 1u)) : 0.35f;
    loops[missing_indices[k]].nominal_rpm = min_rpm + t * (max_rpm - min_rpm);
  }
  std::sort(loops.begin(), loops.end(),
            [](const audio::EngineSampleLoop& a, const audio::EngineSampleLoop& b) {
              return a.nominal_rpm < b.nominal_rpm;
            });
}

bool pcm_has_signal(const std::vector<float>& pcm) {
  for (float s : pcm) {
    if (std::isfinite(s) && std::fabs(s) > 1.0e-4f) return true;
  }
  return false;
}

std::string format_track_display_title(const audio::MusicTrackEntry& meta) {
  if (!meta.artist.empty() && !meta.title.empty()) {
    return meta.artist + " - " + meta.title;
  }
  return meta.title;
}

std::string default_fh2_dj_speaker(std::string_view station) {
  const std::string low = lower_ascii(station);
  if (low.find("pulse") != std::string::npos) return "Amy Simpson";
  if (low.find("bass") != std::string::npos) return "Scott Tyler";
  if (low.find("xs") != std::string::npos) return "Rob da Bank";
  if (low.find("hospital") != std::string::npos) return "Hospital Records";
  if (low.find("ninja") != std::string::npos) return "Ninja Tune";
  if (low.find("levante") != std::string::npos) return "Don Thompson";
  return "Ben & Ashley";
}

void fold_interleaved_to_stereo(const std::vector<float>& inter, int ch, std::vector<float>& stereo_out) {
  stereo_out.clear();
  if (inter.empty() || ch <= 0) return;
  const size_t frames = inter.size() / static_cast<size_t>(ch);
  if (frames == 0u) return;
  if (ch == 2) {
    stereo_out = inter;
    return;
  }
  stereo_out.resize(frames * 2u);
  if (ch == 1) {
    for (size_t i = 0; i < frames; ++i) {
      stereo_out[i * 2u] = inter[i];
      stereo_out[i * 2u + 1u] = inter[i];
    }
  } else if (ch >= 6) {
    constexpr float kFold = 0.70710678f;
    for (size_t i = 0; i < frames; ++i) {
      const float* f = &inter[i * static_cast<size_t>(ch)];
      stereo_out[i * 2u] = std::clamp(f[0] + kFold * f[2] + kFold * f[4], -1.0f, 1.0f);
      stereo_out[i * 2u + 1u] = std::clamp(f[1] + kFold * f[2] + kFold * f[5], -1.0f, 1.0f);
    }
  } else {
    for (size_t i = 0; i < frames; ++i) {
      const float* f = &inter[i * static_cast<size_t>(ch)];
      stereo_out[i * 2u] = f[0];
      stereo_out[i * 2u + 1u] = f[1];
    }
  }
}

bool decode_raw_pcm_to_stereo(const audio::FsbSample& s,
                              std::span<const uint8_t> payload,
                              std::vector<float>& stereo_out,
                              int& out_rate) {
  stereo_out.clear();
  out_rate = (s.rate > 0) ? std::clamp<int>(s.rate, 8000, 192000) : MultiGameAudioHost::kSampleRate;
  const int ch = std::clamp<int>(s.channels ? s.channels : 1, 1, 8);
  const bool is_8bit = ((s.mode & 0x00000008u) != 0u) && ((s.mode & 0x00000010u) == 0u);
  if (is_8bit) {
    const size_t frames = payload.size() / static_cast<size_t>(ch);
    if (frames == 0u) return false;
    std::vector<float> inter(frames * static_cast<size_t>(ch));
    for (size_t i = 0; i < inter.size(); ++i) {
      inter[i] = (static_cast<float>(payload[i]) - 128.0f) / 128.0f;
    }
    fold_interleaved_to_stereo(inter, ch, stereo_out);
    return !stereo_out.empty();
  }
  const size_t frame_bytes = static_cast<size_t>(ch) * 2u;
  const size_t frames = payload.size() / frame_bytes;
  if (frames == 0u) return false;
  std::vector<float> inter(frames * static_cast<size_t>(ch));
  for (size_t i = 0; i < inter.size(); ++i) {
    const int16_t v = static_cast<int16_t>(payload[i * 2u] | (payload[i * 2u + 1u] << 8));
    inter[i] = static_cast<float>(v) / 32768.0f;
  }
  fold_interleaved_to_stereo(inter, ch, stereo_out);
  return !stereo_out.empty();
}

}  // namespace

MultiGameAudioHost::~MultiGameAudioHost() {
  shutdown();
}

void SDLCALL MultiGameAudioHost::sdl_audio_callback(void* userdata,
                                                    SDL_AudioStream* stream,
                                                    int additional_amount,
                                                    int /*total_amount*/) {
  if (!userdata || !stream || additional_amount <= 0) return;
  auto* self = static_cast<MultiGameAudioHost*>(userdata);
  constexpr int kChunkFrames = 512;
  constexpr int kFrameBytes = static_cast<int>(2u * sizeof(float));
  float chunk[kChunkFrames * 2];  // Stack-allocated, zero heap allocations on RT callback.

  int bytes_remaining = additional_amount;
  while (bytes_remaining > 0) {
    const int needed_frames = (bytes_remaining + kFrameBytes - 1) / kFrameBytes;
    const int frames = std::min(kChunkFrames, needed_frames);
    self->mixer_.render_interleaved_f32(chunk, static_cast<size_t>(frames));
    SDL_PutAudioStreamData(stream, chunk, frames * kFrameBytes);
    bytes_remaining -= frames * kFrameBytes;
  }
}

bool MultiGameAudioHost::init(const shift::vfs::VirtualFileSystem& vfs,
                              std::string_view game_id,
                              bool start_muted,
                              bool headless,
                              std::string* error) {
  shutdown();

  vfs_ = &vfs;
  headless_ = headless;
  profile_ = audio::audio_profile_for_game(game_id);
  mixer_.configure(profile_, kSampleRate);
  mixer_.set_muted(start_muted);
  prev_gear_ = 1;
  prev_collision_ = 0.0;
  last_vo_cue_id_.clear();

  discover_music_tracks(vfs);
  if (!tracks_.empty()) {
    size_t initial_track = 0u;
    if (!stations_.empty()) {
      for (size_t i = 0; i < tracks_.size(); ++i) {
        if (tracks_[i].meta.station == stations_[0]) {
          initial_track = i;
          break;
        }
      }
    }
    activate_track(initial_track);
  } else if (!stations_.empty()) {
    current_station_index_ = 0u;
    mixer_.set_music_pcm(nullptr, kSampleRate, {}, stations_[0]);
  }

  // Load a default real FSB4/XMA2 engine bank from the mounted VFS if available.
  (void)load_car_engine_bank("", 7500.0);

  if (!headless_) {
    if ((SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO) == 0u) {
      if (SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        sdl_audio_inited_by_us_ = true;
      } else {
        const std::string msg = std::string("SDL_InitSubSystem(SDL_INIT_AUDIO) failed: ") + SDL_GetError();
        if (error) *error = msg;
        std::fprintf(stderr, "carview(audio): %s\n", msg.c_str());
        return true;
      }
    }

    const SDL_AudioSpec spec{SDL_AUDIO_F32, 2, kSampleRate};
    stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec,
                                        &MultiGameAudioHost::sdl_audio_callback, this);
    if (!stream_) {
      const std::string msg = std::string("SDL_OpenAudioDeviceStream failed: ") + SDL_GetError();
      if (error) *error = msg;
      std::fprintf(stderr, "carview(audio): no playback device (%s)\n", msg.c_str());
      device_active_ = false;
      return true;
    }

    if (!SDL_ResumeAudioStreamDevice(stream_)) {
      const std::string msg = std::string("SDL_ResumeAudioStreamDevice failed: ") + SDL_GetError();
      if (error) *error = msg;
      std::fprintf(stderr, "carview(audio): %s\n", msg.c_str());
      SDL_DestroyAudioStream(stream_);
      stream_ = nullptr;
      device_active_ = false;
      return true;
    }
    device_active_ = true;
  }

  return true;
}

void MultiGameAudioHost::discover_music_tracks(const shift::vfs::VirtualFileSystem& vfs) {
  tracks_.clear();
  stations_.clear();
  radio_vo_cues_.clear();
  radio_vo_rr_cursor_ = 0u;
  cached_radio_fsb_vpath_.clear();
  cached_radio_fsb_size_ = 0u;
  cached_radio_fsb_samples_.clear();
  radio_fsb_headers_loaded_ = false;
  current_track_index_ = 0u;
  current_station_index_ = 0u;

  std::unordered_set<std::string> seen_paths;
  auto collect_prefix = [&](std::string_view prefix) {
    std::vector<std::string> files = vfs.list_files(prefix);
    std::vector<std::string> out;
    out.reserve(files.size());
    for (auto& f : files) {
      if (seen_paths.insert(f).second) {
        out.push_back(std::move(f));
      }
    }
    return out;
  };

  if (profile_.uses_loose_xma_music) {
    // FM3 / FM4: scan media/audio/music/*.xma (skipping *_intro*).
    auto candidates = collect_prefix("media/audio/music");
    if (candidates.empty()) {
      candidates = collect_prefix("audio/music");
    }
    const std::string station = (lower_ascii(profile_.game_id) == "fm4") ? "FM4 Soundtrack" : "FM3 Soundtrack";
    for (const auto& vpath : candidates) {
      if (!ends_with_ci(vpath, ".xma")) continue;
      if (contains_ci(vpath, "_intro")) continue;

      DiscoveredTrack tr{};
      tr.meta.id = vpath;
      tr.meta.title = stem_from_vpath(vpath);
      tr.meta.station = station;
      tr.meta.vfs_path = vpath;
      tr.meta.is_loose_xma = true;
      tr.meta.is_intro_cue = false;
      tr.format = TrackFormat::kLooseXma;
      tracks_.push_back(std::move(tr));
    }
  } else {
    // FH2 / FH1: first check retail radio_music.lst + radio_music.fsb (FH2-28 / FH2-29).
    static constexpr const char* kRadioPrefixes[] = {
        "media/audio/radio",
        "audio/radio",
    };
    for (const char* rpref : kRadioPrefixes) {
      const std::string vo_lst_vpath = std::string(rpref) + "/radio_vo_en.lst";
      if (radio_vo_cues_.empty() && vfs.exists(vo_lst_vpath)) {
        std::vector<uint8_t> vo_bytes;
        if (vfs.read_file(vo_lst_vpath, vo_bytes, nullptr) && !vo_bytes.empty()) {
          const std::string_view vo_text(reinterpret_cast<const char*>(vo_bytes.data()), vo_bytes.size());
          radio_vo_cues_ = audio::parse_fh2_radio_vo_lst(vo_text);
        }
      }
    }

    for (const char* rpref : kRadioPrefixes) {
      const std::string lst_vpath = std::string(rpref) + "/radio_music.lst";
      const std::string fsb_vpath = std::string(rpref) + "/radio_music.fsb";
      if (!vfs.exists(lst_vpath) || !vfs.exists(fsb_vpath)) continue;

      std::vector<uint8_t> lst_bytes;
      if (!vfs.read_file(lst_vpath, lst_bytes, nullptr) || lst_bytes.empty()) continue;

      const std::string_view lst_text(reinterpret_cast<const char*>(lst_bytes.data()), lst_bytes.size());
      auto entries = audio::parse_fh2_radio_music_lst(lst_text);
      if (entries.empty()) continue;

      tracks_.reserve(entries.size());
      for (auto& e : entries) {
        DiscoveredTrack tr{};
        tr.meta.id = fsb_vpath + "#" + std::to_string(e.fsb_subsound_index);
        tr.meta.station = std::move(e.station);
        tr.meta.artist = std::move(e.artist);
        tr.meta.title = std::move(e.title);
        tr.meta.vfs_path = fsb_vpath;
        tr.meta.is_loose_xma = false;
        tr.format = TrackFormat::kFsb4Subsound;
        tr.fsb_subsound_index = e.fsb_subsound_index;
        tracks_.push_back(std::move(tr));
      }
      break;
    }

    if (tracks_.empty()) {
      // Fallback: scan media/audio/music/*.mp3 or media/audio/radio/* (plus .fsb/.fev metadata).
      std::vector<std::string> candidates;
      for (const char* prefix : {"media/audio/music", "media/audio/radio", "audio/music", "audio/radio"}) {
        auto part = collect_prefix(prefix);
        candidates.insert(candidates.end(), std::make_move_iterator(part.begin()),
                          std::make_move_iterator(part.end()));
      }

      std::vector<DiscoveredTrack> mp3_tracks;
      std::vector<DiscoveredTrack> bank_tracks;
      for (const auto& vpath : candidates) {
        if (ends_with_ci(vpath, ".mp3")) {
          DiscoveredTrack tr{};
          tr.meta.id = vpath;
          tr.meta.title = stem_from_vpath(vpath);
          tr.meta.station = infer_station_name(profile_.game_id, vpath);
          tr.meta.vfs_path = vpath;
          tr.meta.is_loose_xma = false;
          tr.format = TrackFormat::kMp3;
          mp3_tracks.push_back(std::move(tr));
        } else if (ends_with_ci(vpath, ".fsb") || ends_with_ci(vpath, ".fev")) {
          DiscoveredTrack tr{};
          tr.meta.id = vpath;
          tr.meta.title = stem_from_vpath(vpath);
          tr.meta.station = infer_station_name(profile_.game_id, vpath);
          tr.meta.vfs_path = vpath;
          tr.meta.is_loose_xma = false;
          tr.format = TrackFormat::kBankMetadata;
          bank_tracks.push_back(std::move(tr));
        }
      }

      if (!mp3_tracks.empty()) {
        tracks_ = std::move(mp3_tracks);
      } else if (!bank_tracks.empty()) {
        tracks_ = std::move(bank_tracks);
      }
    }
  }

  // Build ordered unique station list: canonical driving stations first, then menu/other stations.
  std::unordered_set<std::string> present_stations;
  for (const auto& tr : tracks_) {
    if (!tr.meta.station.empty()) {
      present_stations.insert(tr.meta.station);
    }
  }
  std::unordered_set<std::string> seen_stations;
  for (const auto& canonical : default_fallback_stations(profile_.game_id)) {
    if (present_stations.count(canonical) != 0u && seen_stations.insert(canonical).second) {
      stations_.push_back(canonical);
    }
  }
  for (const auto& tr : tracks_) {
    if (!tr.meta.station.empty() && seen_stations.insert(tr.meta.station).second) {
      stations_.push_back(tr.meta.station);
    }
  }
  if (stations_.empty()) {
    stations_ = default_fallback_stations(profile_.game_id);
  }
}

bool MultiGameAudioHost::ensure_radio_fsb_headers_loaded(std::string_view fsb_vpath) {
  if (!vfs_ || fsb_vpath.empty()) return false;
  if (radio_fsb_headers_loaded_ && cached_radio_fsb_vpath_ == fsb_vpath) {
    return !cached_radio_fsb_samples_.empty();
  }

  cached_radio_fsb_vpath_ = std::string(fsb_vpath);
  cached_radio_fsb_size_ = 0u;
  cached_radio_fsb_samples_.clear();
  radio_fsb_headers_loaded_ = true;

  std::string err;
  const auto fsz = vfs_->file_size(fsb_vpath);
  if (fsz && *fsz >= 48ull) {
    std::vector<uint8_t> head;
    if (vfs_->read_file_range(fsb_vpath, 0u, 48u, head, &err) && head.size() == 48u &&
        head[0] == 'F' && head[1] == 'S' && head[2] == 'B' && head[3] == '4') {
      const uint32_t header_bytes = static_cast<uint32_t>(head[8]) | (static_cast<uint32_t>(head[9]) << 8) |
                                    (static_cast<uint32_t>(head[10]) << 16) | (static_cast<uint32_t>(head[11]) << 24);
      constexpr uint32_t kMaxHeaderBytes = 16u * 1024u * 1024u;
      if (header_bytes <= kMaxHeaderBytes && 48ull + static_cast<uint64_t>(header_bytes) <= *fsz) {
        std::vector<uint8_t> hdr_buf;
        if (vfs_->read_file_range(fsb_vpath, 0u, 48u + static_cast<size_t>(header_bytes), hdr_buf, &err) &&
            hdr_buf.size() == 48u + static_cast<size_t>(header_bytes)) {
          if (audio::read_fsb4(hdr_buf, cached_radio_fsb_samples_, &err, *fsz) &&
              !cached_radio_fsb_samples_.empty()) {
            cached_radio_fsb_size_ = *fsz;
            return true;
          }
        }
      }
    }
  }

  // Fallback for mounts without random-access range reads (only when bank fits safely in memory).
  if (!fsz || *fsz <= 64ull * 1024ull * 1024ull) {
    std::vector<uint8_t> full;
    if (vfs_->read_file(fsb_vpath, full, &err) && full.size() >= 48u) {
      if (audio::read_fsb4(full, cached_radio_fsb_samples_, &err, static_cast<uint64_t>(full.size())) &&
          !cached_radio_fsb_samples_.empty()) {
        cached_radio_fsb_size_ = static_cast<uint64_t>(full.size());
        return true;
      }
    }
  }
  return false;
}

void MultiGameAudioHost::enqueue_station_switch_vo(std::string_view station) {
  if (radio_vo_cues_.empty() || station.empty()) return;

  // Prefer an authentic station-matching DJ stinger from radio_vo_en.lst, then any station VO cue,
  // then a Ben & Ashley / Festival VO cue.
  std::vector<const audio::Fh2RadioLstEntry*> matches;
  for (const auto& cue : radio_vo_cues_) {
    if (cue.station == station && cue.is_stinger) matches.push_back(&cue);
  }
  if (matches.empty()) {
    for (const auto& cue : radio_vo_cues_) {
      if (cue.station == station) matches.push_back(&cue);
    }
  }
  if (matches.empty()) {
    for (const auto& cue : radio_vo_cues_) {
      if (!cue.artist.empty() || cue.station == "Horizon Festival") matches.push_back(&cue);
    }
  }

  const audio::Fh2RadioLstEntry* chosen =
      matches.empty() ? &radio_vo_cues_[radio_vo_rr_cursor_ % radio_vo_cues_.size()]
                      : matches[radio_vo_rr_cursor_ % matches.size()];
  ++radio_vo_rr_cursor_;

  audio::VoCueRequest req{};
  req.cue_id = "fh2_radio_vo_" + std::to_string(chosen->fsb_subsound_index);
  req.speaker = !chosen->artist.empty() ? chosen->artist : default_fh2_dj_speaker(station);
  req.locale = "en";
  req.subtitle_text = req.speaker + ": You're listening to " + std::string(station);
  req.priority = audio::VoPriority::kNavigation;
  req.duration_s = 2.6;
  req.duck_music_gain = profile_.vo_duck_gain;

  if (vo_director_.enqueue(req)) {
    if (const auto* active = vo_director_.active_subtitle()) {
      last_vo_cue_id_ = active->cue_id;
      mixer_.trigger_vo_duck(static_cast<float>(active->remaining_s), active->text);
    }
  }
}

void MultiGameAudioHost::ensure_track_decoded(DiscoveredTrack& track) {
  if (track.decode_attempted || !vfs_) return;
  track.decode_attempted = true;

  if (track.format == TrackFormat::kFsb4Subsound) {
    if (track.fsb_subsound_index < 0) return;
    if (!ensure_radio_fsb_headers_loaded(track.meta.vfs_path)) return;
    const size_t idx = static_cast<size_t>(track.fsb_subsound_index);
    if (idx >= cached_radio_fsb_samples_.size()) return;

    const audio::FsbSample& s = cached_radio_fsb_samples_[idx];
    if (s.bytes == 0u) return;

    const int max_seconds = headless_ ? 10 : 60;
    const size_t max_compressed_bytes = headless_ ? (256u * 1024u) : (2u * 1024u * 1024u);
    size_t read_bytes = std::min<size_t>(static_cast<size_t>(s.bytes), max_compressed_bytes);
    if (s.xma()) {
      read_bytes = (read_bytes / 2048u) * 2048u;
      if (read_bytes < 2048u) return;
    }

    std::vector<uint8_t> payload;
    std::string err;
    if (!vfs_->read_file_range(track.meta.vfs_path, s.offset, read_bytes, payload, &err) ||
        payload.size() < read_bytes) {
      // Fallback for mounts without range reads (only for bounded banks).
      if (cached_radio_fsb_size_ > 64ull * 1024ull * 1024ull) return;
      std::vector<uint8_t> full;
      if (!vfs_->read_file(track.meta.vfs_path, full, &err) ||
          s.offset + static_cast<uint64_t>(read_bytes) > full.size()) {
        return;
      }
      payload.assign(full.begin() + static_cast<std::ptrdiff_t>(s.offset),
                     full.begin() + static_cast<std::ptrdiff_t>(s.offset + read_bytes));
    }

    std::vector<float> stereo;
    int rate = (s.rate > 0) ? std::clamp<int>(s.rate, 8000, 192000) : kSampleRate;

    if (s.xma()) {
      audio::FsbSample dec_sample = s;
      if (read_bytes < static_cast<size_t>(s.bytes)) {
        dec_sample.frames = 0u;
        dec_sample.xma_block_count = 1u;
      }
      std::vector<float> inter;
      int ch = 0;
      int dr = 0;
      if (!audio::decode_xma2_interleaved(dec_sample, payload, inter, ch, dr, &err) || inter.empty()) {
        return;
      }
      rate = (dr > 0) ? dr : rate;
      fold_interleaved_to_stereo(inter, ch, stereo);
    } else if ((s.mode & 0x00000200u) != 0u) {
      int dr = 0;
      if (!audio::decode_mp3_stereo_interleaved(payload, stereo, dr, &err)) {
        return;
      }
      rate = (dr > 0) ? dr : rate;
    } else {
      int dr = 0;
      if (audio::decode_mp3_stereo_interleaved(payload, stereo, dr, &err) && !stereo.empty()) {
        rate = (dr > 0) ? dr : rate;
      } else if (!decode_raw_pcm_to_stereo(s, payload, stereo, rate)) {
        return;
      }
    }

    if (stereo.empty() || rate <= 0) return;
    const size_t max_stereo_floats = static_cast<size_t>(rate) * static_cast<size_t>(max_seconds) * 2u;
    if (stereo.size() > max_stereo_floats) {
      stereo.resize(max_stereo_floats);
    }

    music_director_.clear_playlist();
    music_director_.load_pcm_track(track.meta, stereo, 2, rate);
    track.decoded_pcm = std::make_shared<const std::vector<float>>(std::move(stereo));
    track.decoded_rate = rate;
    return;
  }

  if (track.format == TrackFormat::kLooseXma) {
    std::vector<uint8_t> raw;
    std::string err;
    if (!vfs_->read_file(track.meta.vfs_path, raw, &err) || raw.empty()) {
      return;
    }

    music_director_.clear_playlist();
    if (!music_director_.load_loose_xma_track(track.meta, raw, &err)) {
      return;
    }
    const size_t frames = music_director_.decoded_track_frames(0);
    const int rate = music_director_.decoded_track_rate(0);
    if (frames == 0u || rate <= 0) {
      return;
    }

    auto pcm = std::make_shared<std::vector<float>>(frames * 2u, 0.0f);
    music_director_.set_volume(1.0f);
    music_director_.set_duck_gain(1.0f);
    music_director_.set_paused(false);
    music_director_.select_track(0);
    music_director_.mix_into(pcm->data(), frames, rate);

    track.decoded_pcm = std::move(pcm);
    track.decoded_rate = rate;
    return;
  }

  if (track.format == TrackFormat::kMp3) {
    std::vector<uint8_t> raw;
    std::string err;
    if (!vfs_->read_file(track.meta.vfs_path, raw, &err) || raw.empty()) {
      return;
    }

    std::vector<float> stereo;
    int rate = 0;
    if (!audio::decode_mp3_stereo_interleaved(raw, stereo, rate, &err) || stereo.empty() || rate <= 0) {
      return;
    }

    // Also register with MultiTitleMusicDirector for unified director state.
    music_director_.clear_playlist();
    music_director_.load_pcm_track(track.meta, stereo, 2, rate);

    track.decoded_pcm = std::make_shared<const std::vector<float>>(std::move(stereo));
    track.decoded_rate = rate;
  }
}

void MultiGameAudioHost::activate_track(size_t index) {
  if (tracks_.empty()) return;
  current_track_index_ = index % tracks_.size();
  auto& tr = tracks_[current_track_index_];

  for (size_t i = 0; i < stations_.size(); ++i) {
    if (stations_[i] == tr.meta.station) {
      current_station_index_ = i;
      break;
    }
  }

  ensure_track_decoded(tr);
  const std::string display_title = format_track_display_title(tr.meta);
  if (tr.decoded_pcm && !tr.decoded_pcm->empty()) {
    mixer_.set_music_pcm(tr.decoded_pcm, tr.decoded_rate, display_title, tr.meta.station);
  } else {
    mixer_.set_music_pcm(nullptr, kSampleRate, display_title, tr.meta.station);
  }
}

void MultiGameAudioHost::update(const audio::LiveAudioTelemetry& tel, float dt) {
  mixer_.set_telemetry(tel);

  if (tel.gear != prev_gear_) {
    if (prev_gear_ > 0 && tel.gear > 0 && tel.rpm > tel.redline_rpm * 0.45) {
      mixer_.trigger_gearshift_pop();
    }
    prev_gear_ = tel.gear;
  }

  if (tel.collision_impulse > 0.12 && tel.collision_impulse > prev_collision_ + 0.05) {
    mixer_.trigger_collision_thud(static_cast<float>(tel.collision_impulse));
  }
  prev_collision_ = tel.collision_impulse;

  if (dt > 0.0f) {
    vo_director_.step(static_cast<double>(dt));
    if (const auto* sub = vo_director_.active_subtitle()) {
      if (sub->cue_id != last_vo_cue_id_) {
        last_vo_cue_id_ = sub->cue_id;
        mixer_.trigger_vo_duck(static_cast<float>(sub->remaining_s), sub->text);
      }
    } else {
      last_vo_cue_id_.clear();
    }
  }
}

void MultiGameAudioHost::next_track() {
  if (tracks_.empty()) {
    next_station();
    return;
  }
  activate_track((current_track_index_ + 1u) % tracks_.size());
}

void MultiGameAudioHost::prev_track() {
  if (tracks_.empty()) {
    prev_station();
    return;
  }
  activate_track((current_track_index_ + tracks_.size() - 1u) % tracks_.size());
}

void MultiGameAudioHost::next_station() {
  if (profile_.uses_loose_xma_music || stations_.size() <= 1u) {
    if (!tracks_.empty()) {
      next_track();
    }
    return;
  }
  current_station_index_ = (current_station_index_ + 1u) % stations_.size();
  const std::string& target_station = stations_[current_station_index_];
  bool activated = false;
  for (size_t i = 0; i < tracks_.size(); ++i) {
    if (tracks_[i].meta.station == target_station) {
      activate_track(i);
      activated = true;
      break;
    }
  }
  if (!activated) {
    mixer_.set_music_pcm(nullptr, kSampleRate, {}, target_station);
  }
  enqueue_station_switch_vo(target_station);
}

void MultiGameAudioHost::prev_station() {
  if (profile_.uses_loose_xma_music || stations_.size() <= 1u) {
    if (!tracks_.empty()) {
      prev_track();
    }
    return;
  }
  current_station_index_ = (current_station_index_ + stations_.size() - 1u) % stations_.size();
  const std::string& target_station = stations_[current_station_index_];
  bool activated = false;
  for (size_t i = 0; i < tracks_.size(); ++i) {
    if (tracks_[i].meta.station == target_station) {
      activate_track(i);
      activated = true;
      break;
    }
  }
  if (!activated) {
    mixer_.set_music_pcm(nullptr, kSampleRate, {}, target_station);
  }
  enqueue_station_switch_vo(target_station);
}

void MultiGameAudioHost::toggle_mute() {
  mixer_.set_muted(!mixer_.muted());
}

bool MultiGameAudioHost::muted() const {
  return mixer_.muted();
}

bool MultiGameAudioHost::device_active() const {
  return device_active_;
}

std::string MultiGameAudioHost::now_playing_label() const {
  if (!tracks_.empty() && current_track_index_ < tracks_.size()) {
    const auto& tr = tracks_[current_track_index_];
    const std::string& st = tr.meta.station.empty() ? std::string("Radio") : tr.meta.station;
    const std::string track_desc = format_track_display_title(tr.meta);
    if (!track_desc.empty()) {
      return st + " - " + track_desc;
    }
    return st + " - Track " + std::to_string(current_track_index_ + 1u) + "/" + std::to_string(tracks_.size());
  }
  if (!stations_.empty() && current_station_index_ < stations_.size()) {
    return stations_[current_station_index_];
  }
  return "Radio Off";
}

std::string MultiGameAudioHost::active_vo_subtitle() const {
  std::string sub = mixer_.active_subtitle();
  if (!sub.empty()) return sub;
  if (const auto* active = vo_director_.active_subtitle()) {
    return active->text;
  }
  return {};
}

size_t MultiGameAudioHost::discovered_track_count() const {
  return tracks_.size();
}

bool MultiGameAudioHost::load_car_engine_bank(std::string_view car_media_name, double redline_rpm) {
  if (!vfs_) return false;
  const double clamped_redline = std::clamp(redline_rpm, 3000.0, 16000.0);

  struct BankCandidate {
    std::string vfs_path;
    std::string zip_member;  // empty for loose VFS .fsb files
    std::string label;
    int score = 0;
  };

  std::vector<std::string> audio_files;
  std::unordered_set<std::string> seen_audio_paths;
  auto append_audio_prefix = [&](std::string_view prefix) {
    for (auto& f : vfs_->list_files(prefix)) {
      if (seen_audio_paths.insert(f).second) {
        audio_files.push_back(std::move(f));
      }
    }
  };
  // Explicitly scan FH2 car engine & exhaust directories first, then broad audio roots.
  for (const char* pref : {"media/audio/cars/engines", "media/audio/cars/exhnoise",
                           "audio/cars/engines", "audio/cars/exhnoise",
                           "media/audio", "audio"}) {
    append_audio_prefix(pref);
  }

  std::vector<BankCandidate> candidates;
  std::vector<std::string> zip_archives;
  candidates.reserve(64u);

  for (const auto& vpath : audio_files) {
    if (ends_with_ci(vpath, ".fsb")) {
      if (is_excluded_non_engine_bank(vpath)) continue;
      if (const auto sz = vfs_->file_size(vpath); sz && *sz > 32ull * 1024ull * 1024ull) continue;
      BankCandidate c{};
      c.vfs_path = vpath;
      c.label = vpath;
      c.score = score_engine_bank_candidate(vpath, car_media_name);
      candidates.push_back(std::move(c));
    } else if (ends_with_ci(vpath, ".zip")) {
      if (!is_excluded_non_engine_bank(vpath)) {
        zip_archives.push_back(vpath);
      }
    }
  }

  // Only inspect .zip archives under media/audio/ if no loose .fsb engine banks exist.
  if (candidates.empty() && !zip_archives.empty()) {
    for (const auto& zip_vpath : zip_archives) {
      shift::vfs::StreamingZipArchive zarch;
      std::string err;
      if (!zarch.open(*vfs_, zip_vpath, &err)) continue;
      for (const auto& member : zarch.list_members_with_suffix(".fsb")) {
        if (is_excluded_non_engine_bank(member)) continue;
        BankCandidate c{};
        c.vfs_path = zip_vpath;
        c.zip_member = member;
        c.label = zip_vpath + "::" + member;
        c.score = score_engine_bank_candidate(c.label, car_media_name);
        candidates.push_back(std::move(c));
      }
    }
  }

  if (candidates.empty()) {
    return false;
  }

  std::sort(candidates.begin(), candidates.end(), [](const BankCandidate& a, const BankCandidate& b) {
    if (a.score != b.score) return a.score > b.score;
    return a.label < b.label;
  });

  constexpr size_t kMaxCandidateAttempts = 24u;
  constexpr size_t kMaxDecodedSubsounds = 16u;
  constexpr uint32_t kMaxSubsoundSamples = 192000u;  // <= 4.0 s at 48 kHz
  constexpr size_t kMaxSubsoundXmaBytes = 98304u;    // 48 x 2048-byte packets (~4 s XMA2)

  const size_t attempt_limit = std::min(candidates.size(), kMaxCandidateAttempts);
  for (size_t ci = 0; ci < attempt_limit; ++ci) {
    const auto& cand = candidates[ci];
    std::vector<uint8_t> raw_bank;
    std::string err;
    bool read_ok = false;
    if (cand.zip_member.empty()) {
      read_ok = vfs_->read_file(cand.vfs_path, raw_bank, &err);
    } else {
      shift::vfs::StreamingZipArchive zarch;
      if (zarch.open(*vfs_, cand.vfs_path, &err)) {
        read_ok = zarch.read_member(cand.zip_member, raw_bank, &err);
      }
    }
    if (!read_ok || raw_bank.size() < 48u || raw_bank.size() > 32ull * 1024ull * 1024ull) {
      continue;
    }

    std::vector<audio::FsbSample> samples;
    if (!audio::read_fsb4(raw_bank, samples, &err) || samples.empty()) {
      continue;
    }

    auto bank = std::make_shared<audio::EngineSampleBank>();
    bank->bank_name = cand.zip_member.empty() ? stem_from_vpath(cand.vfs_path) : stem_from_vpath(cand.zip_member);
    if (bank->bank_name.empty()) bank->bank_name = cand.label;

    size_t decoded_count = 0u;
    for (size_t si = 0; si < samples.size() && decoded_count < kMaxDecodedSubsounds; ++si) {
      const auto& s = samples[si];
      if (!s.xma() || s.bytes < 2048u) continue;
      if (s.offset + static_cast<uint64_t>(s.bytes) > raw_bank.size()) continue;

      const int rate = (s.rate > 0) ? std::clamp<int>(s.rate, 8000, 192000) : kSampleRate;
      const uint32_t max_frames_for_rate =
          std::min<uint32_t>(kMaxSubsoundSamples, static_cast<uint32_t>(rate * 4));

      audio::FsbSample dec_sample = s;
      size_t payload_bytes = static_cast<size_t>(s.bytes);
      if (dec_sample.frames > max_frames_for_rate) {
        dec_sample.frames = max_frames_for_rate;
        if (payload_bytes > kMaxSubsoundXmaBytes) {
          payload_bytes = (kMaxSubsoundXmaBytes / 2048u) * 2048u;
        }
      } else if (payload_bytes > kMaxSubsoundXmaBytes * 2u) {
        payload_bytes = ((kMaxSubsoundXmaBytes * 2u) / 2048u) * 2048u;
      }

      const std::span<const uint8_t> raw_xma(raw_bank.data() + static_cast<size_t>(s.offset), payload_bytes);
      audio::PcmSample pcm{};
      if (!audio::decode_xma2_mono(dec_sample, raw_xma, pcm, &err) || pcm.data.empty()) {
        continue;
      }
      if (pcm.data.size() > max_frames_for_rate) {
        pcm.data.resize(max_frames_for_rate);
      }
      if (!pcm_has_signal(pcm.data)) {
        continue;
      }
      ++decoded_count;

      const int pcm_rate = (pcm.rate > 0) ? pcm.rate : rate;
      const std::string low_name = lower_ascii(s.name);
      if (low_name.find("shift") != std::string::npos || low_name.find("gear") != std::string::npos ||
          low_name.find("backfire") != std::string::npos || low_name.find("pop") != std::string::npos) {
        if (bank->gearshift_pcm.empty()) {
          bank->gearshift_pcm = std::move(pcm.data);
          bank->gearshift_rate = pcm_rate;
        }
        continue;
      }
      if (low_name.find("turbo") != std::string::npos || low_name.find("bov") != std::string::npos ||
          low_name.find("blowoff") != std::string::npos || low_name.find("waste") != std::string::npos) {
        if (bank->turbo_blowoff_pcm.empty()) {
          bank->turbo_blowoff_pcm = std::move(pcm.data);
          bank->turbo_blowoff_rate = pcm_rate;
        }
        continue;
      }
      if (low_name.find("skid") != std::string::npos || low_name.find("tyre") != std::string::npos ||
          low_name.find("tire") != std::string::npos || low_name.find("screech") != std::string::npos) {
        if (bank->tyre_screech_pcm.empty()) {
          bank->tyre_screech_pcm = std::move(pcm.data);
          bank->tyre_screech_rate = pcm_rate;
        }
        continue;
      }

      const bool is_off_load = (low_name.find("off") != std::string::npos ||
                                low_name.find("decel") != std::string::npos ||
                                low_name.find("coast") != std::string::npos);

      audio::EngineSampleLoop loop{};
      const uint32_t n_frames = static_cast<uint32_t>(pcm.data.size());
      loop.mono_pcm = std::move(pcm.data);
      loop.sample_rate = pcm_rate;
      loop.nominal_rpm = parse_nominal_rpm_from_name(s.name);
      loop.loop_start = (s.loop_start < n_frames) ? s.loop_start : 0u;
      loop.loop_end = (s.loop_end > loop.loop_start && s.loop_end <= n_frames) ? s.loop_end : n_frames;
      loop.is_on_load = !is_off_load;

      if (is_off_load) {
        bank->off_load_loops.push_back(std::move(loop));
      } else {
        bank->on_load_loops.push_back(std::move(loop));
      }
    }

    if (bank->on_load_loops.empty() && !bank->off_load_loops.empty()) {
      for (auto& loop : bank->off_load_loops) {
        loop.is_on_load = true;
      }
      bank->on_load_loops = std::move(bank->off_load_loops);
      bank->off_load_loops.clear();
    }

    if (!bank->on_load_loops.empty()) {
      assign_missing_rpms_and_sort(bank->on_load_loops, clamped_redline);
      assign_missing_rpms_and_sort(bank->off_load_loops, clamped_redline);
      loaded_engine_loops_ = bank->on_load_loops.size() + bank->off_load_loops.size();
      engine_bank_ = bank;
      mixer_.set_engine_sample_bank(bank);
      std::fprintf(stderr,
                   "carview(audio): loaded engine bank '%s' (%s) -- %zu XMA2 loops (on=%zu off=%zu, shift=%d turbo=%d tyre=%d)\n",
                   bank->bank_name.c_str(), cand.label.c_str(), loaded_engine_loops_,
                   bank->on_load_loops.size(), bank->off_load_loops.size(),
                   bank->gearshift_pcm.empty() ? 0 : 1,
                   bank->turbo_blowoff_pcm.empty() ? 0 : 1,
                   bank->tyre_screech_pcm.empty() ? 0 : 1);
      return true;
    }
  }

  return false;
}

bool MultiGameAudioHost::using_real_xma_engine() const {
  return mixer_.using_real_engine_samples();
}

std::string MultiGameAudioHost::active_engine_bank_name() const {
  return mixer_.active_engine_bank_name();
}

size_t MultiGameAudioHost::loaded_engine_loops() const {
  return loaded_engine_loops_;
}

bool MultiGameAudioHost::render_wav_capture(const std::filesystem::path& wav_path,
                                            std::span<const audio::LiveAudioTelemetry> frames,
                                            double frame_dt_s,
                                            audio::MultiTitleAudioStats* out_stats,
                                            std::string* error) {
  std::shared_ptr<const std::vector<float>> music_pcm;
  int music_rate = kSampleRate;
  if (!tracks_.empty() && current_track_index_ < tracks_.size()) {
    auto& tr = tracks_[current_track_index_];
    ensure_track_decoded(tr);
    music_pcm = tr.decoded_pcm;
    music_rate = tr.decoded_rate;
  }
  return audio::render_wav_capture(wav_path, profile_, frames, frame_dt_s, engine_bank_, music_pcm, music_rate,
                                   kSampleRate, out_stats, error);
}

void MultiGameAudioHost::shutdown() {
  if (stream_) {
    SDL_DestroyAudioStream(stream_);
    stream_ = nullptr;
  }
  if (sdl_audio_inited_by_us_) {
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    sdl_audio_inited_by_us_ = false;
  }
  device_active_ = false;
  vfs_ = nullptr;
  mixer_.set_music_pcm(nullptr, kSampleRate, {}, {});
  mixer_.set_engine_sample_bank(nullptr);
  engine_bank_.reset();
  loaded_engine_loops_ = 0u;
  tracks_.clear();
  stations_.clear();
  radio_vo_cues_.clear();
  radio_vo_rr_cursor_ = 0u;
  cached_radio_fsb_vpath_.clear();
  cached_radio_fsb_size_ = 0u;
  cached_radio_fsb_samples_.clear();
  radio_fsb_headers_loaded_ = false;
  current_track_index_ = 0u;
  current_station_index_ = 0u;
  last_vo_cue_id_.clear();
}

}  // namespace carview
