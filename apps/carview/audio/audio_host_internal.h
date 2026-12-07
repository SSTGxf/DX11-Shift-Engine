// Shared internal helpers for the decomposed carview AudioHost translation units.
#pragma once

#include <chrono>
#include <cstdint>
#include <map>
#include <mutex>
#include <vector>

#include "audio_host.h"

namespace carview::detail {

struct RadioLogoCycleState {
  bool active = false;
  std::chrono::steady_clock::time_point t0{};
  std::vector<int> stations;
};

std::mutex& logo_cycle_mutex();
std::map<const AudioHost*, RadioLogoCycleState>& logo_cycles();
std::vector<uint32_t> placed_ambience_events(const audio::WorldAcousticsData& d);

}  // namespace carview::detail
