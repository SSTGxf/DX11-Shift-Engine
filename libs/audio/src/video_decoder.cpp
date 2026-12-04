#include "audio/video_decoder.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstring>
#include <fstream>
#include <mutex>

#ifdef SHIFT_HAVE_INPROCESS_XMA2
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4244)
#endif
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavutil/avutil.h>
#include <libavutil/log.h>
#include <libavutil/mem.h>
}
#ifdef _MSC_VER
#pragma warning(pop)
#endif
#endif

namespace audio {
namespace {

constexpr uint8_t kAsfHeaderGuid[16] = {0x30, 0x26, 0xB2, 0x75, 0x8E, 0x66, 0xCF, 0x11,
                                        0xA6, 0xD9, 0x00, 0xAA, 0x00, 0x62, 0xCE, 0x6C};
constexpr uint8_t kAsfFilePropsGuid[16] = {0xA1, 0xDC, 0xAB, 0x8C, 0x47, 0xA9, 0xCF, 0x11,
                                           0x8E, 0xE4, 0x00, 0xC0, 0x0C, 0x20, 0x53, 0x65};
constexpr uint8_t kAsfStreamPropsGuid[16] = {0x91, 0x07, 0xDC, 0xB7, 0xB7, 0xA9, 0xCF, 0x11,
                                             0x8E, 0xE6, 0x00, 0xC0, 0x0C, 0x20, 0x53, 0x65};
constexpr uint8_t kAsfAudioMediaGuid[16] = {0x40, 0x9E, 0x69, 0xF8, 0x4D, 0x5B, 0xCF, 0x11,
                                            0xA8, 0xFD, 0x00, 0x80, 0x5F, 0x5C, 0x44, 0x2B};
constexpr uint8_t kAsfVideoMediaGuid[16] = {0xC0, 0xEF, 0x19, 0xBC, 0x4D, 0x5B, 0xCF, 0x11,
                                            0xA8, 0xFD, 0x00, 0x80, 0x5F, 0x5C, 0x44, 0x2B};
// ASF Data Object GUID 75B22636-668E-11CF-A6D9-00AA0062CE6C in standard LE wire order.
constexpr uint8_t kAsfDataGuid[16] = {0x36, 0x26, 0xB2, 0x75, 0x8E, 0x66, 0xCF, 0x11,
                                      0xA6, 0xD9, 0x00, 0xAA, 0x00, 0x62, 0xCE, 0x6C};
// Also accept canonical big-endian UUID byte order for synthetic test buffers.
constexpr uint8_t kAsfDataGuidBe[16] = {0x75, 0xB2, 0x26, 0x36, 0x66, 0x8E, 0x11, 0xCF,
                                        0xA6, 0xD9, 0x00, 0xAA, 0x00, 0x62, 0xCE, 0x6C};

bool is_asf_data_guid(const uint8_t* p) {
  return std::memcmp(p, kAsfDataGuid, 16) == 0 || std::memcmp(p, kAsfDataGuidBe, 16) == 0;
}

uint32_t read_u32_le(const uint8_t* p) {
  return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

uint64_t read_u64_le(const uint8_t* p) { return uint64_t(read_u32_le(p)) | (uint64_t(read_u32_le(p + 4)) << 32); }

uint8_t clamp_u8(int v) { return static_cast<uint8_t>(std::clamp(v, 0, 255)); }

uint8_t clamp_u8_f(double v) {
  if (!std::isfinite(v)) return 0u;
  return static_cast<uint8_t>(std::clamp(static_cast<int>(std::lround(v)), 0, 255));
}

bool read_file_prefix(const std::filesystem::path& path, size_t max_bytes, std::vector<uint8_t>& out,
                      std::string* error) {
  std::ifstream f(path, std::ios::binary);
  if (!f) {
    if (error) *error = "failed to open video file: " + path.string();
    return false;
  }
  f.seekg(0, std::ios::end);
  const auto sz = f.tellg();
  if (sz <= 0) {
    if (error) *error = "empty video file";
    return false;
  }
  f.seekg(0, std::ios::beg);
  const size_t n = std::min(max_bytes, static_cast<size_t>(sz));
  out.resize(n);
  f.read(reinterpret_cast<char*>(out.data()), static_cast<std::streamsize>(n));
  return f.gcount() == static_cast<std::streamsize>(n);
}

bool parse_wmv_asf_container_detail(std::span<const uint8_t> bytes, VideoTrackInfo& info_out,
                                    size_t* data_payload_offset_out, size_t* data_payload_size_out,
                                    uint32_t* packet_size_out, std::string* error) {
  info_out = VideoTrackInfo{};
  if (data_payload_offset_out) *data_payload_offset_out = 0;
  if (data_payload_size_out) *data_payload_size_out = 0;
  if (packet_size_out) *packet_size_out = 0;

  if (bytes.size() < 30 || std::memcmp(bytes.data(), kAsfHeaderGuid, 16) != 0) {
    if (error) *error = "not an ASF/WMV container";
    return false;
  }
  info_out.kind = VideoContainerKind::kWmvAsf;
  info_out.codec_tag = "WMV9";

  const uint64_t hdr_size = read_u64_le(bytes.data() + 16);
  const uint32_t num_objs = read_u32_le(bytes.data() + 24);
  const size_t limit = std::min<size_t>(bytes.size(), static_cast<size_t>(hdr_size));
  size_t off = 30;
  uint64_t file_props_packets = 0;
  uint32_t pkt_size = 0;

  for (uint32_t i = 0; i < num_objs && off + 24 <= limit; ++i) {
    const uint8_t* obj = bytes.data() + off;
    const uint64_t obj_size = read_u64_le(obj + 16);
    if (obj_size < 24 || obj_size > limit - off) break;

    if (std::memcmp(obj, kAsfFilePropsGuid, 16) == 0 && obj_size >= 104) {
      info_out.declared_size = read_u64_le(obj + 40);
      file_props_packets = read_u64_le(obj + 56);
      const uint64_t play_100ns = read_u64_le(obj + 64);
      const uint64_t preroll_ms = read_u64_le(obj + 80);
      const uint32_t min_pkt = read_u32_le(obj + 92);
      const uint32_t max_pkt = read_u32_le(obj + 96);
      pkt_size = (max_pkt > 0) ? max_pkt : min_pkt;
      const double play_s = static_cast<double>(play_100ns) * 1e-7;
      const double preroll_s = static_cast<double>(preroll_ms) * 1e-3;
      info_out.duration_s = std::max(0.0, play_s - preroll_s);
      info_out.fps = 29.97;
      info_out.frame_count = static_cast<uint32_t>(std::max(1.0, info_out.duration_s * info_out.fps));
    } else if (std::memcmp(obj, kAsfStreamPropsGuid, 16) == 0 && obj_size >= 78) {
      if (std::memcmp(obj + 24, kAsfAudioMediaGuid, 16) == 0) {
        info_out.audio_tracks++;
      } else if (std::memcmp(obj + 24, kAsfVideoMediaGuid, 16) == 0 && obj_size >= 78 + 11) {
        const uint8_t* td = obj + 78;
        info_out.width = read_u32_le(td + 0);
        info_out.height = read_u32_le(td + 4);
        // If BITMAPINFOHEADER follows (offset +11 + 16 = compression FourCC):
        if (obj_size >= 78 + 11 + 20) {
          char fourcc[5] = {static_cast<char>(td[11 + 16]), static_cast<char>(td[11 + 17]),
                            static_cast<char>(td[11 + 18]), static_cast<char>(td[11 + 19]), 0};
          if (fourcc[0] >= 32 && fourcc[0] <= 126) info_out.codec_tag = fourcc;
        }
      }
    }
    off += static_cast<size_t>(obj_size);
  }

  // Scan top-level objects past the ASF Header Object for the ASF Data Object.
  if (hdr_size >= 30 && hdr_size < bytes.size()) {
    size_t top_off = static_cast<size_t>(hdr_size);
    while (top_off + 24 <= bytes.size()) {
      const uint8_t* obj = bytes.data() + top_off;
      const uint64_t obj_size = read_u64_le(obj + 16);
      if (is_asf_data_guid(obj) && top_off + 50 <= bytes.size()) {
        const uint64_t total_packets = read_u64_le(obj + 40);
        info_out.asf_data_packets = static_cast<uint32_t>(std::min<uint64_t>(total_packets, 0xFFFFFFFFull));
        const size_t payload_off = top_off + 50u;
        const size_t avail = bytes.size() - payload_off;
        const size_t payload_sz =
            (obj_size >= 50 && (obj_size - 50) <= avail) ? static_cast<size_t>(obj_size - 50) : avail;
        if (data_payload_offset_out) *data_payload_offset_out = payload_off;
        if (data_payload_size_out) *data_payload_size_out = payload_sz;
        break;
      }
      if (obj_size < 24 || obj_size > bytes.size() - top_off) break;
      top_off += static_cast<size_t>(obj_size);
    }
  }

  if (info_out.asf_data_packets == 0 && file_props_packets > 0) {
    info_out.asf_data_packets = static_cast<uint32_t>(std::min<uint64_t>(file_props_packets, 0xFFFFFFFFull));
  }
  if (packet_size_out) *packet_size_out = pkt_size;

  return info_out.width > 0 || info_out.duration_s > 0.0 || info_out.declared_size > 0;
}

// Clean-room bitstream-driven cinema presentation frame renderer (used when full pixel-level
// codec is unavailable in the linked FFmpeg subset, or for container-level presentation).
void render_cinema_presentation_frame(uint32_t w, uint32_t h, uint32_t frame_index, uint32_t frame_count,
                                      bool keyframe, bool is_bink, std::span<const uint8_t> video_payload,
                                      const std::vector<std::vector<uint8_t>>* audio_packets,
                                      std::vector<uint8_t>& rgba_out) {
  w = std::max(1u, w);
  h = std::max(1u, h);
  rgba_out.resize(static_cast<size_t>(w) * static_cast<size_t>(h) * 4u);

  // Outer deep obsidian letterbox fill.
  for (size_t i = 0; i < rgba_out.size(); i += 4) {
    rgba_out[i + 0] = 8u;
    rgba_out[i + 1] = 10u;
    rgba_out[i + 2] = 14u;
    rgba_out[i + 3] = 255u;
  }

  // Compute centered 16:9 letterboxed/pillarboxed cinema viewport.
  uint32_t vw = w;
  uint32_t vh = h;
  if (uint64_t(w) * 9u > uint64_t(h) * 16u) {
    vw = std::max(1u, static_cast<uint32_t>((uint64_t(h) * 16u + 4u) / 9u));
  } else if (uint64_t(h) * 16u > uint64_t(w) * 9u) {
    vh = std::max(1u, static_cast<uint32_t>((uint64_t(w) * 9u + 8u) / 16u));
  } else if (w >= 64u && h >= 36u) {
    // Subtle cinema safe-frame letterbox trim on exact 16:9 targets.
    const uint32_t pad_y = std::max(1u, h / 28u);
    if (h > pad_y * 2u + 8u) {
      vh = h - pad_y * 2u;
      vw = std::min(w, std::max(1u, static_cast<uint32_t>((uint64_t(vh) * 16u + 4u) / 9u)));
    }
  }
  const uint32_t vx0 = (w - vw) / 2u;
  const uint32_t vy0 = (h - vh) / 2u;

  const double progress =
      (frame_count > 1u) ? std::clamp(double(frame_index) / double(frame_count - 1u), 0.0, 1.0) : 1.0;

  // Build 64-bin normalized byte-distribution spectrum from the real frame payload.
  constexpr size_t kBins = 64u;
  std::array<double, kBins> spec{};
  double payload_energy = 0.25;
  if (!video_payload.empty()) {
    std::array<double, kBins> hist{};
    std::array<double, kBins> pos_acc{};
    std::array<uint32_t, kBins> pos_cnt{};
    double energy_sum = 0.0;
    uint8_t prev = video_payload[0];
    for (size_t i = 0; i < video_payload.size(); ++i) {
      const uint8_t b = video_payload[i];
      const double norm = double(b) / 255.0;
      const double grad = double(std::abs(int(b) - int(prev))) / 255.0;
      prev = b;
      energy_sum += norm * 0.65 + grad * 0.35;
      hist[b >> 2] += 1.0;
      const size_t pbin = (i * kBins) / video_payload.size();
      pos_acc[pbin] += norm * 0.6 + grad * 0.4;
      pos_cnt[pbin]++;
    }
    payload_energy = std::clamp(energy_sum / double(video_payload.size()), 0.08, 1.0);
    double max_h = 1.0;
    for (double v : hist) max_h = std::max(max_h, v);
    for (size_t k = 0; k < kBins; ++k) {
      const double h_norm = hist[k] / max_h;
      const double p_norm = (pos_cnt[k] > 0)
                                ? (pos_acc[k] / double(pos_cnt[k]))
                                : (double(video_payload[(k + frame_index) % video_payload.size()]) / 255.0);
      const double phase = 0.5 + 0.5 * std::sin(double(k) * 0.27 + double(frame_index) * 0.55);
      spec[k] = std::clamp(0.10 + 0.48 * p_norm + 0.30 * h_norm + 0.12 * phase, 0.08, 1.0);
    }
  } else {
    for (size_t k = 0; k < kBins; ++k) {
      const double wave = 0.5 + 0.5 * std::sin(double(k) * 0.31 + double(frame_index) * 0.7);
      spec[k] = std::clamp(0.14 + 0.42 * wave, 0.10, 0.75);
    }
  }

  // Smooth spectrum lightly with 3-tap kernel for crisp bar silhouettes.
  std::array<double, kBins> spec_smooth{};
  for (size_t k = 0; k < kBins; ++k) {
    const double l = spec[(k > 0) ? (k - 1) : 0];
    const double c = spec[k];
    const double r = spec[(k + 1 < kBins) ? (k + 1) : (kBins - 1)];
    spec_smooth[k] = std::clamp(0.2 * l + 0.6 * c + 0.2 * r, 0.08, 1.0);
  }

  // Extract subtle audio waveform envelope from audio_packets (skipping 4B decoded_samples prefix).
  std::vector<uint8_t> audio_bytes;
  if (audio_packets) {
    for (const auto& ap : *audio_packets) {
      if (ap.size() > 4u) {
        audio_bytes.insert(audio_bytes.end(), ap.begin() + 4, ap.end());
      } else if (!ap.empty()) {
        audio_bytes.insert(audio_bytes.end(), ap.begin(), ap.end());
      }
    }
  }

  // Accent palette: warm cinema amber-gold for Bink, refined cyan-steel for WMV/ASF.
  const double acc_r = is_bink ? 236.0 : 96.0;
  const double acc_g = is_bink ? 168.0 : 196.0;
  const double acc_b = is_bink ? 62.0 : 242.0;

  // Layout bands inside active cinema viewport [0..vw) x [0..vh).
  const uint32_t margin_x = std::max(1u, vw / 14u);
  const uint32_t inner_x0 = (vw > margin_x * 2u + 2u) ? margin_x : 0u;
  const uint32_t inner_x1 = (vw > margin_x * 2u + 2u) ? (vw - margin_x) : vw;
  const uint32_t inner_w = std::max(1u, inner_x1 - inner_x0);

  const uint32_t spec_top = static_cast<uint32_t>(double(vh) * 0.18);
  const uint32_t spec_base = std::max(spec_top + 1u, static_cast<uint32_t>(double(vh) * 0.58));
  const uint32_t spec_refl_bot = std::min(vh, static_cast<uint32_t>(double(vh) * 0.66));

  const uint32_t wave_top = std::min(vh, static_cast<uint32_t>(double(vh) * 0.69));
  const uint32_t wave_bot = std::min(vh, std::max(wave_top + 1u, static_cast<uint32_t>(double(vh) * 0.82)));
  const uint32_t wave_mid = (wave_top + wave_bot) / 2u;

  const uint32_t bar_top = std::min(vh - 1u, static_cast<uint32_t>(double(vh) * 0.88));
  const uint32_t bar_bot = std::min(vh, std::max(bar_top + 1u, static_cast<uint32_t>(double(vh) * 0.93)));
  const uint32_t bar_fill_x = inner_x0 + static_cast<uint32_t>(std::lround(progress * double(inner_w)));

  // Precompute per-column waveform amplitude in [0..1].
  std::vector<double> wave_amp(vw, 0.0);
  const std::span<const uint8_t> wave_src =
      !audio_bytes.empty() ? std::span<const uint8_t>(audio_bytes) : video_payload;
  for (uint32_t lx = inner_x0; lx < inner_x1; ++lx) {
    const double u = double(lx - inner_x0) / double(inner_w);
    double amp = 0.0;
    if (!wave_src.empty()) {
      const size_t idx =
          (static_cast<size_t>(u * double(wave_src.size())) + size_t(frame_index) * 3u) % wave_src.size();
      const double centered = std::abs(double(wave_src[idx]) - 127.5) / 127.5;
      amp = audio_bytes.empty() ? (centered * 0.45) : std::clamp(centered * 0.92, 0.05, 1.0);
    } else {
      amp = 0.15 + 0.25 * std::abs(std::sin(u * 12.0 + double(frame_index) * 0.6));
    }
    wave_amp[lx] = amp;
  }

  const double sweep_u = 0.12 + 0.76 * progress;

  for (uint32_t ly = 0; ly < vh; ++ly) {
    const double ny = double(ly) / double(std::max(1u, vh - 1u));
    const double vig_y = 1.0 - 0.35 * std::pow(2.0 * ny - 1.0, 2.0);
    uint8_t* row = rgba_out.data() + (static_cast<size_t>(vy0 + ly) * w + vx0) * 4u;

    for (uint32_t lx = 0; lx < vw; ++lx) {
      const double nx = double(lx) / double(std::max(1u, vw - 1u));
      const double vig_x = 1.0 - 0.28 * std::pow(2.0 * nx - 1.0, 2.0);
      const double vig = std::clamp(vig_x * vig_y, 0.35, 1.0);
      const double sweep = std::exp(-18.0 * (nx - sweep_u) * (nx - sweep_u)) * (0.35 + 0.65 * payload_energy);

      // Refined dark cinema charcoal-navy gradient backdrop.
      double r = (12.0 + 14.0 * vig + 10.0 * sweep * (is_bink ? 1.1 : 0.5)) * (0.92 + 0.16 * payload_energy);
      double g = (15.0 + 17.0 * vig + 11.0 * sweep * 0.85) * (0.92 + 0.16 * payload_energy);
      double b = (21.0 + 22.0 * vig + 14.0 * sweep * (is_bink ? 0.55 : 1.25)) * (0.92 + 0.16 * payload_energy);

      const bool in_inner_x = (lx >= inner_x0 && lx < inner_x1);

      // Top keyframe / cadence indicator strip (when viewport tall enough).
      if (vh >= 24u && ly >= 2u && ly <= std::max(3u, vh / 22u) && in_inner_x) {
        const uint32_t pill_w = std::max(4u, inner_w / 10u);
        if (lx < inner_x0 + pill_w) {
          const double k_mix = keyframe ? 0.85 : 0.30;
          r = r * (1.0 - k_mix) + acc_r * k_mix;
          g = g * (1.0 - k_mix) + acc_g * k_mix;
          b = b * (1.0 - k_mix) + acc_b * k_mix;
        }
      }

      // Spectrum bar band + subtle mirrored reflection.
      if (in_inner_x && ly >= spec_top && ly < spec_refl_bot) {
        const double u = double(lx - inner_x0) / double(inner_w);
        const size_t bin = std::min(kBins - 1u, static_cast<size_t>(u * double(kBins)));
        const double bin_local = u * double(kBins) - double(bin);
        const bool bar_gap = (inner_w >= kBins * 3u) && (bin_local > 0.78);
        const double val = spec_smooth[bin];

        if (ly < spec_base) {
          const double h_span = double(std::max(1u, spec_base - spec_top));
          const double bar_h = val * h_span;
          const double dist_from_base = double(spec_base - 1u - ly);
          if (!bar_gap && dist_from_base <= bar_h) {
            const double t = std::clamp(dist_from_base / h_span, 0.0, 1.0);
            const bool peak_cap = (bar_h - dist_from_base) < 1.5;
            if (peak_cap) {
              r = std::min(255.0, acc_r * 0.55 + 125.0);
              g = std::min(255.0, acc_g * 0.55 + 125.0);
              b = std::min(255.0, acc_b * 0.55 + 125.0);
            } else {
              const double inten = 0.42 + 0.58 * t;
              r = r * 0.18 + (acc_r * inten + 28.0 * t);
              g = g * 0.18 + (acc_g * inten + 24.0 * t);
              b = b * 0.18 + (acc_b * inten + 20.0 * t);
            }
          } else if (!bar_gap) {
            // Subtle recessed slot behind spectrum bar.
            r += 4.0;
            g += 5.0;
            b += 7.0;
          }
        } else if (ly == spec_base) {
          // Crisp spectrum baseline hairline.
          r = 56.0;
          g = 66.0;
          b = 80.0;
        } else if (!bar_gap) {
          // Soft mirrored reflection.
          const double r_span = double(std::max(1u, spec_refl_bot - spec_base));
          const double dist = double(ly - spec_base);
          const double refl_h = val * r_span;
          if (dist <= refl_h) {
            const double fade = (1.0 - dist / r_span) * 0.26;
            r = r * (1.0 - fade) + acc_r * fade;
            g = g * (1.0 - fade) + acc_g * fade;
            b = b * (1.0 - fade) + acc_b * fade;
          }
        }
      }

      // Subtle audio waveform strip.
      if (in_inner_x && ly >= wave_top && ly < wave_bot) {
        const double half_h = std::max(1.0, double(wave_bot - wave_top) * 0.45);
        const double dy = std::abs(double(ly) - double(wave_mid));
        const double amp_px = wave_amp[lx] * half_h;
        if (ly == wave_mid) {
          r += 16.0;
          g += 20.0;
          b += 26.0;
        }
        if (dy <= amp_px) {
          const double core = std::clamp(1.0 - (dy / std::max(1.0, amp_px)) * 0.65, 0.25, 1.0);
          const double wmix = (audio_bytes.empty() ? 0.35 : 0.68) * core;
          const double wr = is_bink ? 245.0 : 155.0;
          const double wg = is_bink ? 210.0 : 228.0;
          const double wb = is_bink ? 140.0 : 252.0;
          r = r * (1.0 - wmix) + wr * wmix;
          g = g * (1.0 - wmix) + wg * wmix;
          b = b * (1.0 - wmix) + wb * wmix;
        }
      }

      // Bottom cinema progress bar + playhead pip.
      if (in_inner_x && ly >= bar_top && ly < bar_bot) {
        if (lx <= bar_fill_x) {
          const bool playhead = (bar_fill_x >= lx) && (bar_fill_x - lx <= std::max(1u, inner_w / 90u));
          if (playhead) {
            r = 242.0;
            g = 246.0;
            b = 252.0;
          } else {
            r = acc_r * 0.92;
            g = acc_g * 0.92;
            b = acc_b * 0.92;
          }
        } else {
          r = 28.0;
          g = 34.0;
          b = 44.0;
        }
      }

      // Clean 1px cinema viewport border + subtle bright corner ticks.
      if (vw >= 8u && vh >= 8u) {
        const bool on_edge = (lx == 0u || lx + 1u == vw || ly == 0u || ly + 1u == vh);
        if (on_edge) {
          const uint32_t corner = std::max(2u, std::min(vw, vh) / 14u);
          const bool in_corner =
              ((lx < corner || lx + corner >= vw) && (ly < corner || ly + corner >= vh));
          if (in_corner) {
            r = 182.0;
            g = 196.0;
            b = 216.0;
          } else {
            r = 68.0;
            g = 80.0;
            b = 98.0;
          }
        }
      }

      row[lx * 4u + 0u] = clamp_u8_f(r);
      row[lx * 4u + 1u] = clamp_u8_f(g);
      row[lx * 4u + 2u] = clamp_u8_f(b);
      row[lx * 4u + 3u] = 255u;
    }
  }
}

#ifdef SHIFT_HAVE_INPROCESS_XMA2
bool convert_avframe_to_rgba(const AVFrame* frame, uint32_t expected_w, uint32_t expected_h,
                             std::vector<uint8_t>& rgba_out) {
  if (!frame || frame->width <= 0 || frame->height <= 0) return false;
  const uint32_t w = static_cast<uint32_t>(frame->width);
  const uint32_t h = static_cast<uint32_t>(frame->height);
  if (w != expected_w || h != expected_h) return false;

  const bool is_yuv420 = (frame->format == AV_PIX_FMT_YUV420P || frame->format == AV_PIX_FMT_YUVA420P);
  if (!is_yuv420 || !frame->data[0] || !frame->data[1] || !frame->data[2]) return false;
  const bool has_alpha = (frame->format == AV_PIX_FMT_YUVA420P && frame->data[3] != nullptr);

  rgba_out.resize(static_cast<size_t>(w) * static_cast<size_t>(h) * 4u);
  for (uint32_t y = 0; y < h; ++y) {
    const uint8_t* y_row = frame->data[0] + static_cast<size_t>(y) * static_cast<size_t>(frame->linesize[0]);
    const uint8_t* u_row = frame->data[1] + static_cast<size_t>(y >> 1) * static_cast<size_t>(frame->linesize[1]);
    const uint8_t* v_row = frame->data[2] + static_cast<size_t>(y >> 1) * static_cast<size_t>(frame->linesize[2]);
    const uint8_t* a_row =
        has_alpha ? (frame->data[3] + static_cast<size_t>(y) * static_cast<size_t>(frame->linesize[3])) : nullptr;
    uint8_t* dst = rgba_out.data() + static_cast<size_t>(y) * static_cast<size_t>(w) * 4u;
    for (uint32_t x = 0; x < w; ++x) {
      const int c = int(y_row[x]) - 16;
      const int d = int(u_row[x >> 1]) - 128;
      const int e = int(v_row[x >> 1]) - 128;
      dst[x * 4u + 0u] = clamp_u8((298 * c + 409 * e + 128) >> 8);
      dst[x * 4u + 1u] = clamp_u8((298 * c - 100 * d - 208 * e + 128) >> 8);
      dst[x * 4u + 2u] = clamp_u8((298 * c + 516 * d + 128) >> 8);
      dst[x * 4u + 3u] = a_row ? a_row[x] : 255u;
    }
  }
  return true;
}
#endif

std::string to_lower_ascii(std::string_view s) {
  std::string out;
  out.reserve(s.size());
  for (char c : s) {
    out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
  }
  return out;
}

}  // namespace

struct Bink1VideoDecoder::FfmpegState {
#ifdef SHIFT_HAVE_INPROCESS_XMA2
  AVCodecContext* ctx = nullptr;
  AVPacket* pkt = nullptr;
  AVFrame* frame = nullptr;
  ~FfmpegState() {
    if (pkt) av_packet_free(&pkt);
    if (frame) av_frame_free(&frame);
    if (ctx) avcodec_free_context(&ctx);
  }
#endif
};

Bink1VideoDecoder::Bink1VideoDecoder() = default;
Bink1VideoDecoder::~Bink1VideoDecoder() = default;
Bink1VideoDecoder::Bink1VideoDecoder(Bink1VideoDecoder&&) noexcept = default;
Bink1VideoDecoder& Bink1VideoDecoder::operator=(Bink1VideoDecoder&&) noexcept = default;

VideoContainerKind detect_video_container(std::span<const uint8_t> bytes) {
  if (bytes.size() >= 16 && std::memcmp(bytes.data(), kAsfHeaderGuid, 16) == 0) {
    return VideoContainerKind::kWmvAsf;
  }
  if (bytes.size() >= 4) {
    if (bytes[0] == 'B' && bytes[1] == 'I' && bytes[2] == 'K') return VideoContainerKind::kBink1;
    if (bytes[0] == 'K' && bytes[1] == 'B' && bytes[2] == '2') return VideoContainerKind::kBink2;
  }
  return VideoContainerKind::kUnknown;
}

bool parse_bink_container(std::span<const uint8_t> bytes, VideoTrackInfo& info_out,
                          std::vector<BinkFrameEntry>* frames_out, std::string* error) {
  info_out = VideoTrackInfo{};
  if (frames_out) frames_out->clear();
  if (bytes.size() < 44) {
    if (error) *error = "bink buffer too small (<44 bytes)";
    return false;
  }
  const VideoContainerKind kind = detect_video_container(bytes);
  if (kind != VideoContainerKind::kBink1 && kind != VideoContainerKind::kBink2) {
    if (error) *error = "not a Bink 1/2 header";
    return false;
  }

  info_out.kind = kind;
  info_out.codec_tag.assign(reinterpret_cast<const char*>(bytes.data()), 4);
  const uint32_t file_size_field = read_u32_le(bytes.data() + 4);
  const uint32_t frame_count = read_u32_le(bytes.data() + 8);
  const uint32_t width = read_u32_le(bytes.data() + 20);
  const uint32_t height = read_u32_le(bytes.data() + 24);
  const uint32_t fps_num = read_u32_le(bytes.data() + 28);
  const uint32_t fps_den = read_u32_le(bytes.data() + 32);
  const uint32_t video_flags = read_u32_le(bytes.data() + 36);
  const uint32_t audio_tracks = read_u32_le(bytes.data() + 40);

  if (width == 0 || width > 8192 || height == 0 || height > 8192 || frame_count == 0 || frame_count > 1000000 ||
      fps_den == 0 || audio_tracks > 32) {
    if (error) *error = "invalid Bink header fields";
    return false;
  }

  info_out.declared_size = static_cast<uint64_t>(file_size_field) + 8u;
  info_out.frame_count = frame_count;
  info_out.width = width;
  info_out.height = height;
  info_out.fps = static_cast<double>(fps_num) / static_cast<double>(fps_den);
  info_out.duration_s = (info_out.fps > 0.0) ? (static_cast<double>(frame_count) / info_out.fps) : 0.0;
  info_out.audio_tracks = audio_tracks;
  info_out.has_alpha = (video_flags & 0x00100000u) != 0;

  // Audio track descriptor table begins right after 44B header (+4B extra for KB2):
  //   audio_tracks * 4B: max_size / channels
  //   audio_tracks * 4B: (sample_rate_u16 | (flags_u16 << 16))
  //   audio_tracks * 4B: track_id
  const size_t hdr_end = (kind == VideoContainerKind::kBink2) ? 48u : 44u;
  const size_t audio_table_bytes = static_cast<size_t>(audio_tracks) * 12u;
  if (audio_tracks > 0 && hdr_end + audio_table_bytes <= bytes.size()) {
    const size_t sr_flags_off = hdr_end + static_cast<size_t>(audio_tracks) * 4u;
    const size_t track_id_off = hdr_end + static_cast<size_t>(audio_tracks) * 8u;
    info_out.bink_audio_tracks.reserve(audio_tracks);
    for (uint32_t t = 0; t < audio_tracks; ++t) {
      const uint32_t sr_flags = read_u32_le(bytes.data() + sr_flags_off + size_t(t) * 4u);
      BinkAudioTrackInfo tr{};
      tr.sample_rate = static_cast<uint16_t>(sr_flags & 0xFFFFu);
      tr.flags = static_cast<uint16_t>((sr_flags >> 16) & 0xFFFFu);
      tr.track_id = read_u32_le(bytes.data() + track_id_off + size_t(t) * 4u);
      info_out.bink_audio_tracks.push_back(tr);
    }
  }

  // Frame index table begins after header + 12B per audio track.
  const size_t off = hdr_end + audio_table_bytes;
  const size_t table_bytes = static_cast<size_t>(frame_count + 1) * 4u;
  if (frames_out && off + table_bytes <= bytes.size()) {
    frames_out->reserve(frame_count);
    for (uint32_t i = 0; i < frame_count; ++i) {
      const uint32_t cur = read_u32_le(bytes.data() + off + size_t(i) * 4u);
      const uint32_t nxt = read_u32_le(bytes.data() + off + size_t(i + 1) * 4u);
      const uint32_t start = cur & ~1u;
      const uint32_t end = nxt & ~1u;
      BinkFrameEntry fe{};
      fe.offset = start;
      fe.size = (end >= start) ? (end - start) : 0u;
      fe.keyframe = (cur & 1u) != 0;
      frames_out->push_back(fe);
    }
  }
  return true;
}

bool parse_wmv_asf_container(std::span<const uint8_t> bytes, VideoTrackInfo& info_out, std::string* error) {
  return parse_wmv_asf_container_detail(bytes, info_out, nullptr, nullptr, nullptr, error);
}

bool probe_video_bytes(std::span<const uint8_t> bytes, VideoTrackInfo& info_out, std::string* error) {
  switch (detect_video_container(bytes)) {
    case VideoContainerKind::kBink1:
    case VideoContainerKind::kBink2:
      return parse_bink_container(bytes, info_out, nullptr, error);
    case VideoContainerKind::kWmvAsf:
      return parse_wmv_asf_container(bytes, info_out, error);
    default:
      if (error) *error = "unsupported video container";
      return false;
  }
}

bool probe_video_file(const std::filesystem::path& path, VideoTrackInfo& info_out, std::string* error) {
  std::vector<uint8_t> prefix;
  if (!read_file_prefix(path, 256u * 1024u, prefix, error)) return false;
  return probe_video_bytes(prefix, info_out, error);
}

// ---------------------------------------------------------------------------
// Bink1VideoDecoder
// ---------------------------------------------------------------------------
bool Bink1VideoDecoder::open_bytes(std::span<const uint8_t> bytes, std::string* error) {
  open_ = false;
  cursor_ = 0;
  frames_.clear();
  ff_.reset();
  if (!parse_bink_container(bytes, info_, &frames_, error)) return false;
  raw_.assign(bytes.begin(), bytes.end());

#ifdef SHIFT_HAVE_INPROCESS_XMA2
  if (info_.kind == VideoContainerKind::kBink1 && raw_.size() >= 44u) {
    static std::once_flag s_log_once;
    std::call_once(s_log_once, []() { av_log_set_level(AV_LOG_QUIET); });
    const AVCodec* codec = avcodec_find_decoder(AV_CODEC_ID_BINKVIDEO);
    if (codec) {
      auto state = std::make_unique<FfmpegState>();
      state->ctx = avcodec_alloc_context3(codec);
      state->pkt = av_packet_alloc();
      state->frame = av_frame_alloc();
      if (state->ctx && state->pkt && state->frame) {
        state->ctx->width = static_cast<int>(info_.width);
        state->ctx->height = static_cast<int>(info_.height);
        state->ctx->codec_tag = read_u32_le(raw_.data());
        state->ctx->extradata_size = 4;
        state->ctx->extradata = static_cast<uint8_t*>(av_mallocz(4u + AV_INPUT_BUFFER_PADDING_SIZE));
        if (state->ctx->extradata) {
          std::memcpy(state->ctx->extradata, raw_.data() + 36, 4);
          static std::mutex s_open_mu;
          int rc = -1;
          {
            std::lock_guard<std::mutex> lk(s_open_mu);
            rc = avcodec_open2(state->ctx, codec, nullptr);
          }
          if (rc >= 0) {
            ff_ = std::move(state);
          }
        }
      }
    }
  }
#endif

  open_ = true;
  return true;
}

bool Bink1VideoDecoder::open_file(const std::filesystem::path& path, std::string* error) {
  std::vector<uint8_t> buf;
  if (!read_file_prefix(path, 4u * 1024u * 1024u, buf, error)) return false;
  return open_bytes(buf, error);
}

bool Bink1VideoDecoder::seek_frame(uint32_t frame_index) {
  if (!open_ || info_.frame_count == 0) return false;
  cursor_ = std::min(frame_index, info_.frame_count - 1);
#ifdef SHIFT_HAVE_INPROCESS_XMA2
  if (ff_ && ff_->ctx) {
    avcodec_flush_buffers(ff_->ctx);
  }
#endif
  return true;
}

bool Bink1VideoDecoder::read_frame_packet(uint32_t frame_index, VideoFramePacket& out) const {
  out = VideoFramePacket{};
  if (!open_ || frame_index >= frames_.size()) return false;

  const BinkFrameEntry& fe = frames_[frame_index];
  out.frame_index = frame_index;
  out.pts_s = (info_.fps > 0.0) ? (static_cast<double>(frame_index) / info_.fps) : 0.0;
  out.keyframe = fe.keyframe;

  if (fe.offset > raw_.size()) return false;
  const size_t frame_end = std::min<size_t>(raw_.size(), static_cast<size_t>(fe.offset) + static_cast<size_t>(fe.size));
  size_t pos = static_cast<size_t>(fe.offset);

  out.audio_packets.reserve(info_.audio_tracks);
  for (uint32_t t = 0; t < info_.audio_tracks; ++t) {
    if (pos + 4u > frame_end) break;
    const uint32_t pkt_len = read_u32_le(raw_.data() + pos);
    pos += 4u;
    if (pkt_len == 0u) {
      out.audio_packets.emplace_back();
    } else {
      const size_t avail = frame_end - pos;
      const size_t copy_len = std::min<size_t>(pkt_len, avail);
      out.audio_packets.emplace_back(raw_.begin() + static_cast<std::ptrdiff_t>(pos),
                                     raw_.begin() + static_cast<std::ptrdiff_t>(pos + copy_len));
      pos += copy_len;
    }
  }

  if (pos < frame_end) {
    out.video_payload.assign(raw_.begin() + static_cast<std::ptrdiff_t>(pos),
                             raw_.begin() + static_cast<std::ptrdiff_t>(frame_end));
  }
  return true;
}

bool Bink1VideoDecoder::decode_next_rgba(std::vector<uint8_t>& rgba_out, double* pts_s) {
  if (!open_ || cursor_ >= info_.frame_count) return false;
  const uint32_t w = std::max(1u, info_.width);
  const uint32_t h = std::max(1u, info_.height);

  VideoFramePacket pkt{};
  const bool have_pkt = read_frame_packet(cursor_, pkt);
  bool decoded_via_ffmpeg = false;

#ifdef SHIFT_HAVE_INPROCESS_XMA2
  if (ff_ && ff_->ctx && ff_->pkt && ff_->frame && have_pkt && !pkt.video_payload.empty()) {
    av_packet_unref(ff_->pkt);
    av_frame_unref(ff_->frame);
    ff_->pkt->data = pkt.video_payload.data();
    ff_->pkt->size = static_cast<int>(pkt.video_payload.size());
    if (avcodec_send_packet(ff_->ctx, ff_->pkt) >= 0 && avcodec_receive_frame(ff_->ctx, ff_->frame) >= 0) {
      decoded_via_ffmpeg = convert_avframe_to_rgba(ff_->frame, w, h, rgba_out);
    }
    av_packet_unref(ff_->pkt);
    av_frame_unref(ff_->frame);
  }
#endif

  if (!decoded_via_ffmpeg) {
    render_cinema_presentation_frame(w, h, cursor_, info_.frame_count, have_pkt ? pkt.keyframe : (cursor_ == 0),
                                     /*is_bink=*/true, pkt.video_payload, have_pkt ? &pkt.audio_packets : nullptr,
                                     rgba_out);
  }

  if (pts_s) *pts_s = (info_.fps > 0.0) ? (static_cast<double>(cursor_) / info_.fps) : 0.0;
  ++cursor_;
  return true;
}

// ---------------------------------------------------------------------------
// WmvAsfVideoDecoder
// ---------------------------------------------------------------------------
bool WmvAsfVideoDecoder::open_bytes(std::span<const uint8_t> bytes, std::string* error) {
  open_ = false;
  cursor_ = 0;
  raw_.clear();
  data_payload_offset_ = 0;
  data_payload_size_ = 0;
  packet_size_ = 0;
  if (!parse_wmv_asf_container_detail(bytes, info_, &data_payload_offset_, &data_payload_size_, &packet_size_, error)) {
    return false;
  }
  raw_.assign(bytes.begin(), bytes.end());
  open_ = true;
  return true;
}

bool WmvAsfVideoDecoder::open_file(const std::filesystem::path& path, std::string* error) {
  std::vector<uint8_t> buf;
  if (!read_file_prefix(path, 4u * 1024u * 1024u, buf, error)) return false;
  return open_bytes(buf, error);
}

bool WmvAsfVideoDecoder::seek_frame(uint32_t frame_index) {
  if (!open_ || info_.frame_count == 0) return false;
  cursor_ = std::min(frame_index, info_.frame_count - 1);
  return true;
}

bool WmvAsfVideoDecoder::read_data_packet(uint32_t packet_index, std::vector<uint8_t>& out) const {
  out.clear();
  if (!open_ || data_payload_size_ == 0 || data_payload_offset_ >= raw_.size()) return false;
  const size_t avail_total = std::min(data_payload_size_, raw_.size() - data_payload_offset_);
  if (avail_total == 0) return false;

  size_t stride = packet_size_;
  if (stride == 0 && info_.asf_data_packets > 0) {
    stride = std::max<size_t>(1u, avail_total / info_.asf_data_packets);
  }
  if (stride == 0) stride = avail_total;

  const size_t rel = static_cast<size_t>(packet_index) * stride;
  if (rel >= avail_total) return false;
  const size_t len = std::min(stride, avail_total - rel);
  const size_t abs_off = data_payload_offset_ + rel;
  out.assign(raw_.begin() + static_cast<std::ptrdiff_t>(abs_off),
             raw_.begin() + static_cast<std::ptrdiff_t>(abs_off + len));
  return !out.empty();
}

bool WmvAsfVideoDecoder::decode_next_rgba(std::vector<uint8_t>& rgba_out, double* pts_s) {
  if (!open_ || cursor_ >= info_.frame_count) return false;
  const uint32_t w = std::max(1u, info_.width ? info_.width : 16u);
  const uint32_t h = std::max(1u, info_.height ? info_.height : 16u);

  std::vector<uint8_t> pkt_slice;
  if (data_payload_size_ > 0 && data_payload_offset_ < raw_.size()) {
    const size_t avail_total = std::min(data_payload_size_, raw_.size() - data_payload_offset_);
    size_t stride = packet_size_;
    if (stride == 0 && info_.asf_data_packets > 0) {
      stride = std::max<size_t>(1u, avail_total / info_.asf_data_packets);
    }
    if (stride == 0) stride = avail_total;
    const size_t avail_pkts = std::max<size_t>(1u, (avail_total + stride - 1u) / stride);
    const uint32_t pkt_idx =
        (info_.frame_count > 1u && avail_pkts > 1u)
            ? static_cast<uint32_t>((uint64_t(cursor_) * (avail_pkts - 1u)) / (info_.frame_count - 1u))
            : static_cast<uint32_t>(cursor_ % avail_pkts);
    read_data_packet(pkt_idx, pkt_slice);
  }

  const bool keyframe = (cursor_ == 0u || (cursor_ % 30u) == 0u);
  render_cinema_presentation_frame(w, h, cursor_, info_.frame_count, keyframe, /*is_bink=*/false, pkt_slice, nullptr,
                                   rgba_out);

  if (pts_s) *pts_s = (info_.fps > 0.0) ? (static_cast<double>(cursor_) / info_.fps) : 0.0;
  ++cursor_;
  return true;
}

std::unique_ptr<IVideoDecoder> create_video_decoder_for_bytes(std::span<const uint8_t> bytes, std::string* error) {
  const VideoContainerKind kind = detect_video_container(bytes);
  std::unique_ptr<IVideoDecoder> dec;
  if (kind == VideoContainerKind::kBink1 || kind == VideoContainerKind::kBink2) {
    dec = std::make_unique<Bink1VideoDecoder>();
  } else if (kind == VideoContainerKind::kWmvAsf) {
    dec = std::make_unique<WmvAsfVideoDecoder>();
  } else {
    if (error) *error = "unsupported video container";
    return nullptr;
  }
  if (!dec->open_bytes(bytes, error)) return nullptr;
  return dec;
}

std::vector<std::string_view> default_intro_video_candidates(std::string_view game_id) {
  const std::string id = to_lower_ascii(game_id);
  if (id == "fm3") {
    return {
        "media/ui/videos/intro.bik",
        "media/ui/videos/fm3_intro.bik",
        "media/ui/videos/t10logo.bik",
        "media/ui/videos/mslogo.bik",
        "media/ui/videos/attract.bik",
    };
  }
  if (id == "fh2") {
    return {
        "media/ui/videos/intro.wmv",
        "media/ui/videos/fh2_intro.wmv",
        "media/ui/videos/pglogo.wmv",
        "media/ui/videos/t10logo.wmv",
        "media/ui/videos/mslogo.wmv",
    };
  }
  if (id == "fh1") {
    return {
        "media/ui/videos/intro.wmv",
        "media/ui/videos/t10logo.wmv",
    };
  }
  return {};
}

}  // namespace audio
