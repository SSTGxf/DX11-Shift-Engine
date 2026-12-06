#include "multi_game_fmv_runner.h"

#include <algorithm>
#include <cstdio>

#include "shift/core/string_utils.h"
#include "stb_image_write.h"

namespace carview {
namespace {

std::string resolve_fmv_vpath_ci(const shift::vfs::VirtualFileSystem& vfs, std::string_view requested) {
  if (requested.empty()) return {};
  if (vfs.exists(requested)) return std::string(requested);
  const std::string low_req = shift::core::lower_ascii(requested);
  if (vfs.exists(low_req)) return low_req;
  const size_t slash = low_req.find_last_of("/\\");
  const std::string fname = (slash == std::string::npos) ? low_req : low_req.substr(slash + 1u);
  for (std::string_view dir : {"media/ui/videos", "Media/ui/Videos", "media/videos", "videos"}) {
    for (const auto& f : vfs.list_files(dir)) {
      const std::string fl = shift::core::lower_ascii(f);
      if (fl == low_req || fl.ends_with("/" + fname) || fl.ends_with("\\" + fname)) {
        return f;
      }
    }
  }
  return {};
}

}  // namespace

bool MultiGameFmvRunner::start(const shift::vfs::VirtualFileSystem& vfs, std::string_view vpath, bool skippable,
                               bool loop, double fallback_duration_s, std::string* note) {
  stop();
  active_vpath_ = std::string(vpath);
  skippable_ = skippable;
  loop_ = loop;
  fallback_duration_s_ = std::clamp(fallback_duration_s, 0.1, 10.0);
  clock_s_ = 0.0;
  next_frame_s_ = 0.0;
  frames_decoded_ = 0u;
  has_frame_ = false;
  finished_ = false;
  active_ = true;

  const std::string resolved = resolve_fmv_vpath_ci(vfs, vpath);
  if (resolved.empty()) {
    if (note) *note = "fmv missing in VFS (" + active_vpath_ + "), using timed splash fallback";
    return false;
  }
  active_vpath_ = resolved;

  std::vector<uint8_t> bytes;
  const uint64_t fsz = vfs.file_size(resolved).value_or(0ull);
  const uint64_t read_len = (fsz > 0ull) ? std::min<uint64_t>(fsz, 16ull * 1024ull * 1024ull) : 0ull;
  bool ok = (read_len > 0ull) && vfs.read_file_range(resolved, 0, size_t(read_len), bytes, nullptr);
  if (!ok) ok = vfs.read_file(resolved, bytes, nullptr);

  std::string verr;
  decoder_ = ok ? audio::create_video_decoder_for_bytes(bytes, &verr) : nullptr;
  if (!decoder_ || !decoder_->is_open()) {
    decoder_.reset();
    if (note) *note = "fmv decode unavailable (" + resolved + ": " + verr + "), using timed splash fallback";
    return false;
  }

  const auto& info = decoder_->info();
  video_w_ = info.width;
  video_h_ = info.height;
  video_fps_ = (info.fps >= 10.0 && info.fps <= 120.0) ? info.fps : 30.0;
  double pts = 0.0;
  if (decoder_->decode_next_rgba(frame_rgba_, &pts) && video_w_ > 0u && video_h_ > 0u &&
      frame_rgba_.size() >= size_t(video_w_) * size_t(video_h_) * 4u) {
    has_frame_ = true;
    frames_decoded_ = 1u;
  }
  if (note) {
    char buf[220];
    std::snprintf(buf, sizeof(buf), "fmv-start: %s (%s %ux%u %.1ffps frames=%u)", resolved.c_str(),
                  info.codec_tag.c_str(), video_w_, video_h_, video_fps_, info.frame_count);
    *note = buf;
  }
  return true;
}

void MultiGameFmvRunner::skip() {
  if (!active_ || !skippable_) return;
  active_ = false;
  finished_ = true;
}

void MultiGameFmvRunner::stop() {
  decoder_.reset();
  frame_rgba_.clear();
  video_w_ = 0u;
  video_h_ = 0u;
  clock_s_ = 0.0;
  next_frame_s_ = 0.0;
  frames_decoded_ = 0u;
  has_frame_ = false;
  active_ = false;
  finished_ = false;
  active_vpath_.clear();
}

bool MultiGameFmvRunner::step_and_render(Renderer* renderer, Ui4GpuBridge& bridge, double dt_s, uint32_t fb_w,
                                         uint32_t fb_h, ui::List& out_ui) {
  if (!active_) return false;
  clock_s_ += std::clamp(dt_s, 0.0, 0.1);

  if (decoder_ && decoder_->is_open()) {
    const double frame_step = 1.0 / std::max(10.0, video_fps_);
    if (clock_s_ >= next_frame_s_) {
      next_frame_s_ = clock_s_ + frame_step;
      double pts = 0.0;
      if (decoder_->decode_next_rgba(frame_rgba_, &pts)) {
        has_frame_ = (video_w_ > 0u && video_h_ > 0u && frame_rgba_.size() >= size_t(video_w_) * size_t(video_h_) * 4u);
        ++frames_decoded_;
      } else if (loop_) {
        (void)decoder_->seek_frame(0u);
        if (decoder_->decode_next_rgba(frame_rgba_, &pts)) {
          has_frame_ = true;
          ++frames_decoded_;
        }
      } else {
        active_ = false;
        finished_ = true;
        return false;
      }
    }
  } else if (!loop_ && clock_s_ >= fallback_duration_s_) {
    active_ = false;
    finished_ = true;
    return false;
  }

  const float w = float(std::max<uint32_t>(1u, fb_w));
  const float h = float(std::max<uint32_t>(1u, fb_h));
  out_ui.rect(0.0f, 0.0f, w, h, ui::rgba(0, 0, 0, 255));

  if (has_frame_ && renderer && video_w_ > 0u && video_h_ > 0u) {
    const Ui4AtlasSlot slot =
        bridge.upload_rgba(renderer, "__fmv_active_frame", video_w_, video_h_, frame_rgba_, /*force_update=*/true,
                           /*max_dim=*/1024u);
    if (slot.valid) {
      const float src_aspect = float(video_w_) / float(video_h_);
      const float dst_aspect = w / h;
      float dw = w;
      float dh = h;
      if (dst_aspect > src_aspect) {
        dw = h * src_aspect;
      } else {
        dh = w / src_aspect;
      }
      const float dx = 0.5f * (w - dw);
      const float dy = 0.5f * (h - dh);
      out_ui.image(dx, dy, dx + dw, dy + dh, slot.uv, ui::rgba(255, 255, 255, 255));
    }
  } else {
    ui::TextStyle title_ts{};
    title_ts.size = std::max(24.0f, h * 0.05f);
    title_ts.color = ui::rgba(255, 255, 255, 240);
    out_ui.text(w * 0.08f, h * 0.44f, "FORZA HORIZON 2", title_ts);
    ui::TextStyle sub_ts{};
    sub_ts.size = std::max(14.0f, h * 0.022f);
    sub_ts.color = ui::rgba(246, 152, 24, 230);
    out_ui.text(w * 0.08f, h * 0.52f, "SOUTHERN EUROPE FESTIVAL", sub_ts);
  }

  if (skippable_ && !loop_) {
    ui::TextStyle hint{};
    hint.size = std::max(12.0f, h * 0.018f);
    hint.color = ui::rgba(220, 224, 232, 185);
    out_ui.text(w * 0.72f, h * 0.92f, "[A / ENTER] SKIP", hint);
  }
  return true;
}

int run_multi_game_play_intro_cli(const DriveConfig& cfg, const shift::vfs::VirtualFileSystem& vfs,
                                  std::string_view game_id, std::string_view badge) {
  if (!cfg.play_intro) return -1;
  std::string intro_vpath = resolve_fmv_vpath_ci(vfs, cfg.intro_video_vpath);
  if (intro_vpath.empty()) {
    for (std::string_view cand : audio::default_intro_video_candidates(game_id)) {
      intro_vpath = resolve_fmv_vpath_ci(vfs, cand);
      if (!intro_vpath.empty()) break;
    }
  }
  if (intro_vpath.empty()) {
    uint64_t best_sz = 0;
    for (std::string_view dir : {"media/ui/videos", "media/videos", "videos"}) {
      for (const auto& f : vfs.list_files(dir)) {
        if (!shift::core::iends_with_ascii(f, ".bik") && !shift::core::iends_with_ascii(f, ".wmv")) continue;
        if (shift::core::icontains_ascii(f, "loading")) continue;
        const uint64_t sz = vfs.file_size(f).value_or(1ull);
        if (intro_vpath.empty() || sz > best_sz) {
          best_sz = sz;
          intro_vpath = f;
        }
      }
    }
  }
  if (intro_vpath.empty()) {
    std::printf("[%.*s] fmv-intro: no .bik/.wmv intro video found in VFS\n", int(badge.size()), badge.data());
    return -1;
  }

  std::vector<uint8_t> vid_bytes;
  const uint64_t fsz = vfs.file_size(intro_vpath).value_or(0ull);
  const uint64_t read_len = (fsz > 0ull) ? std::min<uint64_t>(fsz, 8ull * 1024ull * 1024ull) : 0ull;
  bool ok = (read_len > 0ull) && vfs.read_file_range(intro_vpath, 0, size_t(read_len), vid_bytes, nullptr);
  if (!ok) ok = vfs.read_file(intro_vpath, vid_bytes, nullptr);
  std::string verr;
  auto decoder = ok ? audio::create_video_decoder_for_bytes(vid_bytes, &verr) : nullptr;
  if (!decoder || !decoder->is_open()) {
    std::printf("[%.*s] fmv-intro: skipped %s (%s)\n", int(badge.size()), badge.data(), intro_vpath.c_str(),
                verr.c_str());
    return -1;
  }
  const auto& vinfo = decoder->info();
  const uint32_t target_frame = vinfo.frame_count > 12u ? std::min<uint32_t>(12u, vinfo.frame_count / 4u) : 0u;
  (void)decoder->seek_frame(target_frame);
  std::vector<uint8_t> frame_rgba;
  double pts_s = 0.0;
  const bool decoded = decoder->decode_next_rgba(frame_rgba, &pts_s);
  std::printf("[%.*s] fmv-intro: path=%s codec=%s %ux%u fps=%.2f frames=%u audio=%u decoded=%d\n", int(badge.size()),
              badge.data(), intro_vpath.c_str(), vinfo.codec_tag.c_str(), vinfo.width, vinfo.height, vinfo.fps,
              vinfo.frame_count, vinfo.audio_tracks, decoded ? 1 : 0);
  if (cfg.headless && decoded && !cfg.out.empty() && vinfo.width > 0u && vinfo.height > 0u &&
      frame_rgba.size() >= size_t(vinfo.width) * size_t(vinfo.height) * 4u) {
    if (stbi_write_png(cfg.out.c_str(), int(vinfo.width), int(vinfo.height), 4, frame_rgba.data(),
                       int(vinfo.width * 4u))) {
      std::printf("[%.*s] fmv-wrote %s (%ux%u, frame=%u, pts=%.2fs)\n", int(badge.size()), badge.data(),
                  cfg.out.c_str(), vinfo.width, vinfo.height, target_frame, pts_s);
    }
    return 0;
  }
  return -1;
}

}  // namespace carview
