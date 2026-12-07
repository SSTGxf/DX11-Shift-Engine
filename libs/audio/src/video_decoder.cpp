#include "audio/video_decoder.h"

#include "shift/core/io_utils.h"
#include "shift/core/string_utils.h"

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

bool read_video_prefix(const std::filesystem::path& path, size_t max_bytes, std::vector<uint8_t>& out,
                       std::string* error) {
  if (!shift::core::read_binary_file_prefix(path, max_bytes, out)) {
    if (error) *error = "failed to open video file: " + path.string();
    return false;
  }
  if (out.empty()) {
    if (error) *error = "empty video file";
    return false;
  }
  return true;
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
  if (!read_video_prefix(path, 256u * 1024u, prefix, error)) return false;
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
  if (!read_video_prefix(path, 4u * 1024u * 1024u, buf, error)) return false;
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
    rgba_out.clear();
    return false;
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
  if (!read_video_prefix(path, 4u * 1024u * 1024u, buf, error)) return false;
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
  // WmvAsfVideoDecoder parses ASF container metadata & raw data packets only.
  // Real WMV9/VC-1 + WMA Pro playback runs through carview::FmvPlayer (Media Foundation / FFmpeg).
  (void)pts_s;
  rgba_out.clear();
  return false;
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
  const std::string id = shift::core::lower_ascii(game_id);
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
