// Full-length FSB4/XMA2/MP3/PCM radio track decoder (AUD-202).
// Removes the legacy 2 MiB / 60s truncation and xma_block_count=1 clamping so
// radio tracks stream their full retail duration in both live and headless runs.
#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "audio/fsb4.h"
#include "shift/vfs/vfs.h"

namespace carview {

// Safety ceiling for a single compressed FSB4 radio subsound (32 MiB covers
// full 10+ minute stereo XMA2/MP3 retail tracks while guarding malformed headers).
constexpr size_t kMaxRadioTrackCompressedBytes = 32u * 1024u * 1024u;

void fold_radio_interleaved_to_stereo(const std::vector<float>& interleaved, int channels,
                                      std::vector<float>& stereo_out);

bool decode_radio_raw_pcm_to_stereo(const audio::FsbSample& sample, std::span<const uint8_t> payload, int default_rate,
                                    std::vector<float>& stereo_out, int& out_rate);

// Decodes an entire FSB4 radio subsound (XMA2, MP3, or raw PCM) to interleaved
// stereo float32 PCM without truncating at 60 seconds or 2 MiB.
bool decode_full_fsb4_radio_track(const shift::vfs::VirtualFileSystem& vfs, std::string_view fsb_vpath,
                                  uint64_t fsb_size, const audio::FsbSample& sample, int default_rate,
                                  std::vector<float>& stereo_out, int& out_rate, std::string* error = nullptr);

}  // namespace carview
