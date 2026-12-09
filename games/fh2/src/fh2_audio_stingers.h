// Zero-allocation RT audio synthesis helpers for FH2 race pack sub-bass,
// countdown stingers, and freeroam activity cues.
#pragma once

#include <cstddef>
#include <cstdint>

#include "games/fh2/fh2_live_audio_engine.h"

namespace shift::games::fh2 {

void mix_fh2_race_pack_and_stinger(float* out_interleaved, size_t frames, int sample_rate, int mode, double load_norm,
                                   uint32_t stinger_seq, bool stinger_is_go, Fh2RaceStingerRtState& st);

void mix_fh2_freeroam_stinger(float* out_interleaved, size_t frames, int sample_rate, uint32_t seq, uint8_t kind,
                              float sfx_gain, Fh2FreeroamStingerRtState& st);

void apply_fh2_menu_audio_filter(float* out_interleaved, size_t frames, int sample_rate, int menu_mode,
                                 Fh2MenuAudioRtState& st);

void apply_fh2_rewind_audio_filter(float* out_interleaved, size_t frames, int sample_rate, int rewind_mode,
                                   Fh2MenuAudioRtState& st);

}  // namespace shift::games::fh2
