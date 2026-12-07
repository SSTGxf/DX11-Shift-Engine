#include "audio_host.h"

#include <algorithm>
#include <cstdlib>

namespace carview {
namespace {

float parse_pct(const std::string& s, float fallback, float lo, float hi) {
  char* end = nullptr;
  const double v = std::strtod(s.c_str(), &end);
  if (end == s.c_str()) return fallback;
  return std::clamp(float(v / 100.0), lo, hi);
}

}  // namespace

bool AudioConfig::parse_arg(const std::vector<std::string>& args, size_t& i, AudioConfig& out) {
  const std::string& a = args[i];
  auto has_next = [&]() { return i + 1 < args.size(); };
  if (a == "--no-sound") {
    out.sound = false;
    return true;
  }
  if (a == "--no-radio") {
    out.radio_on = false;
    return true;
  }
  if (a == "--no-radio-dj") {
    out.radio_dj = false;
    return true;
  }
  if (a == "--no-satnav") {
    out.satnav_on = false;
    return true;
  }
  if (a == "--satnav") {
    out.satnav_on = true;
    return true;
  }
  if (a == "--mute") {
    out.mute = true;
    return true;
  }
  if (a == "--full-dynamic-range") {
    out.full_dynamic_range = true;
    out.playback_system = audio::PlaybackSystem::kFullDynamicRange;
    return true;
  }
  if (a == "--tv-speakers") {
    out.playback_system = audio::PlaybackSystem::kTv;
    return true;
  }
  if (a == "--playback-system" && has_next()) {
    std::string v = args[++i];
    for (char& c : v) c = char(std::tolower(static_cast<unsigned char>(c)));
    if (v == "tv" || v == "television")
      out.playback_system = audio::PlaybackSystem::kTv;
    else if (v == "headphones" || v == "headphone")
      out.playback_system = audio::PlaybackSystem::kHeadphones;
    else if (v == "car" || v == "caraudio" || v == "car_audio")
      out.playback_system = audio::PlaybackSystem::kCarAudio;
    else if (v == "full" || v == "fdr" || v == "fulldynamicrange") {
      out.playback_system = audio::PlaybackSystem::kFullDynamicRange;
      out.full_dynamic_range = true;
    } else {
      out.playback_system = audio::PlaybackSystem::kHomeTheater;
    }
    return true;
  }
  if (a == "--your-music") {
    out.your_music = true;
    return true;
  }
  if (a == "--your-music-shuffle") {
    out.your_music_shuffle = true;
    return true;
  }
  if (a == "--master-volume" && has_next()) {
    out.master_volume = parse_pct(args[++i], 1.0f, 0.0f, 1.0f);
    return true;
  }
  if (a == "--radio-volume" && has_next()) {
    out.radio_volume = parse_pct(args[++i], 1.0f, 0.0f, 1.0f);
    return true;
  }
  if (a == "--your-music-volume" && has_next()) {
    out.your_music_volume = parse_pct(args[++i], 1.0f, 0.0f, 2.0f);
    return true;
  }
  struct BusFlag {
    const char* flag;
    audio::Bus bus;
  };
  static constexpr BusFlag kBusFlags[] = {
      {"--mix-engine", audio::Bus::kEngine},
      {"--mix-other-cars", audio::Bus::kOtherCars},
      {"--mix-tyres", audio::Bus::kTyres},
      {"--mix-wind", audio::Bus::kWind},
      {"--mix-ambience", audio::Bus::kAmbience},
      {"--mix-music", audio::Bus::kMusic},
      {"--mix-ui", audio::Bus::kUi},
      {"--mix-vo", audio::Bus::kVo},
  };
  for (const auto& bf : kBusFlags) {
    if (a == bf.flag && has_next()) {
      out.bus_mix[size_t(bf.bus)] = parse_pct(args[++i], 1.0f, 0.0f, 2.0f);
      return true;
    }
  }
  return false;
}

AudioConfig AudioConfig::from_tokens(const std::vector<std::string>& tokens) {
  AudioConfig cfg;
  for (size_t i = 0; i < tokens.size(); ++i) parse_arg(tokens, i, cfg);
  return cfg;
}

}  // namespace carview
