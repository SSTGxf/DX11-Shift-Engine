#include "radio_stream_decoder.h"

#include <algorithm>
#include <cstddef>

#include "audio/live_multi_title_mixer.h"
#include "audio/xma_decode.h"

namespace carview {

void fold_radio_interleaved_to_stereo(const std::vector<float>& interleaved, int channels,
                                      std::vector<float>& stereo_out) {
  stereo_out.clear();
  if (interleaved.empty() || channels <= 0) return;
  const size_t ch = static_cast<size_t>(channels);
  const size_t frames = interleaved.size() / ch;
  if (frames == 0u) return;
  stereo_out.resize(frames * 2u, 0.0f);
  if (channels == 1) {
    for (size_t i = 0; i < frames; ++i) {
      stereo_out[i * 2u] = interleaved[i];
      stereo_out[i * 2u + 1u] = interleaved[i];
    }
  } else if (channels >= 6) {
    constexpr float kFold = 0.70710678f;
    for (size_t i = 0; i < frames; ++i) {
      const float* f = &interleaved[i * ch];
      stereo_out[i * 2u] = std::clamp(f[0] + kFold * f[2] + kFold * f[4], -1.0f, 1.0f);
      stereo_out[i * 2u + 1u] = std::clamp(f[1] + kFold * f[2] + kFold * f[5], -1.0f, 1.0f);
    }
  } else {
    for (size_t i = 0; i < frames; ++i) {
      const float* f = &interleaved[i * ch];
      stereo_out[i * 2u] = f[0];
      stereo_out[i * 2u + 1u] = f[1];
    }
  }
}

bool decode_radio_raw_pcm_to_stereo(const audio::FsbSample& sample, std::span<const uint8_t> payload, int default_rate,
                                    std::vector<float>& stereo_out, int& out_rate) {
  stereo_out.clear();
  out_rate = (sample.rate > 0) ? std::clamp<int>(sample.rate, 8000, 192000) : default_rate;
  const int ch = std::clamp<int>(sample.channels ? sample.channels : 1, 1, 8);
  const bool is_8bit = ((sample.mode & 0x00000008u) != 0u) && ((sample.mode & 0x00000010u) == 0u);
  if (is_8bit) {
    const size_t frames = payload.size() / static_cast<size_t>(ch);
    if (frames == 0u) return false;
    std::vector<float> inter(frames * static_cast<size_t>(ch));
    for (size_t i = 0; i < inter.size(); ++i) {
      inter[i] = (static_cast<float>(payload[i]) - 128.0f) / 128.0f;
    }
    fold_radio_interleaved_to_stereo(inter, ch, stereo_out);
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
  fold_radio_interleaved_to_stereo(inter, ch, stereo_out);
  return !stereo_out.empty();
}

bool decode_full_fsb4_radio_track(const shift::vfs::VirtualFileSystem& vfs, std::string_view fsb_vpath,
                                  uint64_t fsb_size, const audio::FsbSample& sample, int default_rate,
                                  std::vector<float>& stereo_out, int& out_rate, std::string* error) {
  stereo_out.clear();
  out_rate = (sample.rate > 0) ? std::clamp<int>(sample.rate, 8000, 192000) : default_rate;
  if (sample.bytes == 0u) {
    if (error) *error = "empty FSB4 sample";
    return false;
  }

  size_t read_bytes = std::min<size_t>(static_cast<size_t>(sample.bytes), kMaxRadioTrackCompressedBytes);
  if (sample.xma()) {
    read_bytes = (read_bytes / 2048u) * 2048u;
    if (read_bytes < 2048u) {
      if (error) *error = "XMA2 sample smaller than 2048-byte packet";
      return false;
    }
  }

  std::vector<uint8_t> payload;
  std::string err;
  if (!vfs.read_file_range(fsb_vpath, sample.offset, read_bytes, payload, &err) || payload.size() < read_bytes) {
    if (fsb_size > 64ull * 1024ull * 1024ull) {
      if (error) *error = err.empty() ? "range read failed on large FSB4 bank" : err;
      return false;
    }
    std::vector<uint8_t> full;
    if (!vfs.read_file(fsb_vpath, full, &err) || sample.offset + static_cast<uint64_t>(read_bytes) > full.size()) {
      if (error) *error = err.empty() ? "FSB4 read_file fallback failed" : err;
      return false;
    }
    payload.assign(full.begin() + static_cast<std::ptrdiff_t>(sample.offset),
                   full.begin() + static_cast<std::ptrdiff_t>(sample.offset + read_bytes));
  }

  if (sample.xma()) {
    // Preserve full xma_block_count and declared sample.frames whenever the entire
    // subsound was read (no more forced xma_block_count = 1u truncation!).
    audio::FsbSample dec_sample = sample;
    if (read_bytes < static_cast<size_t>(sample.bytes)) {
      dec_sample.frames = 0u;
    }
    std::vector<float> inter;
    int ch = 0;
    int dr = 0;
    if (!audio::decode_xma2_interleaved(dec_sample, payload, inter, ch, dr, &err) || inter.empty()) {
      if (error) *error = err.empty() ? "XMA2 decode failed" : err;
      return false;
    }
    out_rate = (dr > 0) ? dr : out_rate;
    fold_radio_interleaved_to_stereo(inter, ch, stereo_out);
    return !stereo_out.empty();
  }

  if ((sample.mode & 0x00000200u) != 0u) {
    int dr = 0;
    if (!audio::decode_mp3_stereo_interleaved(payload, stereo_out, dr, &err) || stereo_out.empty()) {
      if (error) *error = err.empty() ? "MP3 decode failed" : err;
      return false;
    }
    out_rate = (dr > 0) ? dr : out_rate;
    return true;
  }

  int dr = 0;
  if (audio::decode_mp3_stereo_interleaved(payload, stereo_out, dr, &err) && !stereo_out.empty()) {
    out_rate = (dr > 0) ? dr : out_rate;
    return true;
  }
  if (!decode_radio_raw_pcm_to_stereo(sample, payload, default_rate, stereo_out, out_rate)) {
    if (error) *error = "raw PCM decode failed";
    return false;
  }
  return true;
}

}  // namespace carview
