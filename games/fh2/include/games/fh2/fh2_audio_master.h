// FH2 retail console mastering bus & stereo Southern Europe world ambience
// processor for SPVA Pillar 6 Audio Mix parity.
#pragma once

#include <cstdint>
#include <filesystem>
#include <span>
#include <string>

#include "audio/live_multi_title_mixer.h"

namespace shift::games::fh2 {

// Applies FH2's FreeRoam console mastering EQ (sub-bass HPF, 500 Hz presence,
// 3.5 kHz gentle high-shelf), stereo Southern Europe open-world ambience bed,
// and throttle-coupled dynamic bus scaling to an exported stereo 48 kHz WAV.
bool apply_fh2_retail_master_wav(const std::filesystem::path& wav_path,
                                 std::span<const audio::LiveAudioTelemetry> frames, double frame_dt_s,
                                 std::string* error = nullptr);

}  // namespace shift::games::fh2
