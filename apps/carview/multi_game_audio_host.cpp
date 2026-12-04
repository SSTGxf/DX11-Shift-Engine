#include "multi_game_audio_host.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <unordered_set>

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
    activate_track(0u);
  } else if (!stations_.empty()) {
    current_station_index_ = 0u;
    mixer_.set_music_pcm(nullptr, kSampleRate, {}, stations_[0]);
  }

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
    // FH2 / FH1: scan media/audio/music/*.mp3 or media/audio/radio/* (plus .fsb/.fev metadata).
    std::vector<std::string> candidates;
    for (const char* prefix : {"media/audio/music", "media/audio/radio", "audio/music", "audio/radio"}) {
      auto part = collect_prefix(prefix);
      candidates.insert(candidates.end(), std::make_move_iterator(part.begin()), std::make_move_iterator(part.end()));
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

  // Build ordered unique station list from discovered tracks (or clean title fallback).
  std::unordered_set<std::string> seen_stations;
  for (const auto& tr : tracks_) {
    if (!tr.meta.station.empty() && seen_stations.insert(tr.meta.station).second) {
      stations_.push_back(tr.meta.station);
    }
  }
  if (stations_.empty()) {
    stations_ = default_fallback_stations(profile_.game_id);
  }
}

void MultiGameAudioHost::ensure_track_decoded(DiscoveredTrack& track) {
  if (track.decode_attempted || !vfs_) return;
  track.decode_attempted = true;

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
  if (tr.decoded_pcm && !tr.decoded_pcm->empty()) {
    mixer_.set_music_pcm(tr.decoded_pcm, tr.decoded_rate, tr.meta.title, tr.meta.station);
  } else {
    mixer_.set_music_pcm(nullptr, kSampleRate, tr.meta.title, tr.meta.station);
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
  for (size_t i = 0; i < tracks_.size(); ++i) {
    if (tracks_[i].meta.station == target_station) {
      activate_track(i);
      return;
    }
  }
  mixer_.set_music_pcm(nullptr, kSampleRate, {}, target_station);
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
  for (size_t i = 0; i < tracks_.size(); ++i) {
    if (tracks_[i].meta.station == target_station) {
      activate_track(i);
      return;
    }
  }
  mixer_.set_music_pcm(nullptr, kSampleRate, {}, target_station);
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
  tracks_.clear();
  stations_.clear();
  current_track_index_ = 0u;
  current_station_index_ = 0u;
  last_vo_cue_id_.clear();
}

}  // namespace carview
