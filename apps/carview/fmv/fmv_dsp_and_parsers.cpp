// Pure FMV DSP, XML (.def / subtitle) parsing, aspect fit, subtitle wrap, and PLL sync.
#include "fmv/fmv_internal.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

#include "audio/xml.h"
#include "shift/core/string_utils.h"

namespace carview {
namespace {

void wrap_push_long_token(const std::string& tok, float limit, const ui::TextStyle& ts, std::vector<std::string>& lines,
                          std::string& cur) {
  size_t i = 0;
  while (i < tok.size()) {
    size_t step = 1;
    const unsigned char b = static_cast<unsigned char>(tok[i]);
    if ((b & 0xE0u) == 0xC0u) {
      step = 2;
    } else if ((b & 0xF0u) == 0xE0u) {
      step = 3;
    } else if ((b & 0xF8u) == 0xF0u) {
      step = 4;
    }
    step = std::min(step, tok.size() - i);
    const std::string cp = tok.substr(i, step);
    const std::string cand = cur + cp;
    if (!cur.empty() && ui::List::measure(cand, ts) > limit) {
      lines.push_back(cur);
      cur = cp;
    } else {
      cur = cand;
    }
    i += step;
  }
}

void wrap_paragraph_line(std::string_view para, float limit, const ui::TextStyle& ts, std::vector<std::string>& lines) {
  std::string cur;
  size_t p = 0;
  while (p < para.size()) {
    while (p < para.size() && (para[p] == ' ' || para[p] == '\t' || para[p] == '\r')) ++p;
    if (p >= para.size()) break;
    size_t end = p;
    while (end < para.size() && para[end] != ' ' && para[end] != '\t' && para[end] != '\r') ++end;
    const std::string word(para.substr(p, end - p));
    p = end;
    if (word.empty()) continue;
    const std::string cand = cur.empty() ? word : (cur + " " + word);
    if (ui::List::measure(cand, ts) <= limit) {
      cur = cand;
      continue;
    }
    if (!cur.empty()) {
      lines.push_back(cur);
      cur.clear();
    }
    if (ui::List::measure(word, ts) <= limit) {
      cur = word;
    } else {
      wrap_push_long_token(word, limit, ts, lines, cur);
    }
  }
  if (!cur.empty()) lines.push_back(cur);
}

}  // namespace

namespace fmv_detail {

bool is_wmv_path(const std::filesystem::path& p) {
  return shift::core::lower_ascii(p.extension().string()) == ".wmv";
}

bool is_wmv_asf_bytes(std::span<const uint8_t> bytes) {
  // ASF Header Object GUID: 75B22630-668E-11CF-A6D9-00AA0062CE6C.
  static constexpr uint8_t kAsfGuid[16] = {
      0x30, 0x26, 0xB2, 0x75, 0x8E, 0x66, 0xCF, 0x11, 0xA6, 0xD9, 0x00, 0xAA, 0x00, 0x62, 0xCE, 0x6C,
  };
  return bytes.size() >= sizeof(kAsfGuid) && std::memcmp(bytes.data(), kAsfGuid, sizeof(kAsfGuid)) == 0;
}

}  // namespace fmv_detail

void downmix_interleaved_to_stereo(const float* src, int src_channels, size_t frames, float* dst_stereo) {
  if (!src || !dst_stereo || frames == 0) return;
  const int ch = std::max(1, src_channels);
  if (ch == 2) {
    std::memcpy(dst_stereo, src, frames * 2 * sizeof(float));
    return;
  }
  if (ch == 1) {
    for (size_t i = 0; i < frames; ++i) {
      dst_stereo[2 * i] = src[i];
      dst_stereo[2 * i + 1] = src[i];
    }
    return;
  }
  constexpr float kFold = 0.70710678f;
  if (ch >= 6) {
    // ITU / FMOD 5.1 (FL, FR, C, LFE, BL, BR) -> stereo fold; 7.1 adds SL/SR.
    for (size_t i = 0; i < frames; ++i) {
      const float* f = src + i * size_t(ch);
      float l = f[0] + kFold * f[2] + kFold * f[4];
      float r = f[1] + kFold * f[2] + kFold * f[5];
      if (ch >= 8) {
        l += kFold * f[6];
        r += kFold * f[7];
      }
      dst_stereo[2 * i] = std::clamp(l, -1.0f, 1.0f);
      dst_stereo[2 * i + 1] = std::clamp(r, -1.0f, 1.0f);
    }
    return;
  }
  if (ch == 4) {
    // Quad (FL, FR, BL, BR) -> stereo fold.
    for (size_t i = 0; i < frames; ++i) {
      const float* f = src + i * 4;
      dst_stereo[2 * i] = std::clamp(f[0] + kFold * f[2], -1.0f, 1.0f);
      dst_stereo[2 * i + 1] = std::clamp(f[1] + kFold * f[3], -1.0f, 1.0f);
    }
    return;
  }
  for (size_t i = 0; i < frames; ++i) {
    const float* f = src + i * size_t(ch);
    dst_stereo[2 * i] = f[0];
    dst_stereo[2 * i + 1] = f[1];
  }
}

size_t resample_stereo_linear(const float* src, size_t in_frames, int src_rate, int dst_rate, double& pos,
                              float prev[2], bool& have_prev, std::vector<float>& out) {
  out.clear();
  if (!src || in_frames == 0 || src_rate <= 0 || dst_rate <= 0) return 0;
  if (src_rate == dst_rate) {
    out.assign(src, src + in_frames * 2);
    prev[0] = src[2 * (in_frames - 1)];
    prev[1] = src[2 * (in_frames - 1) + 1];
    have_prev = true;
    pos = 0.0;
    return in_frames;
  }
  const double step = double(src_rate) / double(dst_rate);
  out.reserve(size_t(double(in_frames) / step + 4.0) * 2);
  if (!have_prev && pos < 0.0) pos = 0.0;
  while (pos < double(in_frames)) {
    if (pos < 0.0) {
      const float t = float(std::clamp(pos + 1.0, 0.0, 1.0));
      out.push_back(prev[0] + (src[0] - prev[0]) * t);
      out.push_back(prev[1] + (src[1] - prev[1]) * t);
    } else {
      const size_t i0 = size_t(pos);
      const double frac = pos - double(i0);
      if (i0 + 1 < in_frames) {
        const float f = float(frac);
        out.push_back(src[2 * i0] + (src[2 * (i0 + 1)] - src[2 * i0]) * f);
        out.push_back(src[2 * i0 + 1] + (src[2 * (i0 + 1) + 1] - src[2 * i0 + 1]) * f);
      } else if (frac <= 1e-6) {
        out.push_back(src[2 * i0]);
        out.push_back(src[2 * i0 + 1]);
      } else {
        break;
      }
    }
    pos += step;
  }
  prev[0] = src[2 * (in_frames - 1)];
  prev[1] = src[2 * (in_frames - 1) + 1];
  have_prev = true;
  pos -= double(in_frames);
  return out.size() / 2;
}

void fmv_fit_aspect_size(int src_w, int src_h, int max_w, int max_h, int& out_w, int& out_h) {
  const int mw = std::max(16, max_w);
  const int mh = std::max(16, max_h);
  if (src_w <= 0 || src_h <= 0) {
    out_w = mw;
    out_h = mh;
    return;
  }
  const double src_aspect = double(src_w) / double(src_h);
  const double dst_aspect = double(mw) / double(mh);
  if (src_aspect >= dst_aspect) {
    out_w = mw;
    out_h = std::max(16, int(std::lround(double(mw) / src_aspect)));
  } else {
    out_h = mh;
    out_w = std::max(16, int(std::lround(double(mh) * src_aspect)));
  }
  out_w = std::max(16, out_w & ~1);
  out_h = std::max(16, out_h & ~1);
}

int FmvStreamDef::audio_stream_id_for(std::string_view language) const {
  if (audio.empty()) return -1;
  const std::string want = shift::core::upper_ascii(language.empty() ? "EN" : language);
  for (const auto& t : audio) {
    if (shift::core::upper_ascii(t.lang) == want && t.id >= 0) return t.id;
  }
  for (const auto& t : audio) {
    if (shift::core::upper_ascii(t.lang) == "EN" && t.id >= 0) return t.id;
  }
  for (const auto& t : audio) {
    if (t.id >= 0) return t.id;
  }
  return -1;
}

int FmvStreamDef::audio_index_for(std::string_view language) const {
  if (const int id = audio_stream_id_for(language); id >= 0) return id;
  if (audio.empty()) return 0;
  const std::string want = shift::core::upper_ascii(language.empty() ? "EN" : language);
  for (size_t i = 0; i < audio.size(); ++i) {
    if (shift::core::upper_ascii(audio[i].lang) == want) return int(i);
  }
  for (size_t i = 0; i < audio.size(); ++i) {
    if (shift::core::upper_ascii(audio[i].lang) == "EN") return int(i);
  }
  return 0;
}

bool parse_fmv_def(std::string_view xml, FmvStreamDef& out) {
  out = FmvStreamDef{};
  audio::XmlNode root;
  if (!audio::parse_xml(xml, root, nullptr)) return false;
  const audio::XmlNode* def = audio::iequals(root.name, "StreamDefinition") ? &root : root.child("StreamDefinition");
  if (!def) {
    for (const auto& c : root.children) {
      if (audio::iequals(c.name, "StreamDefinition")) {
        def = &c;
        break;
      }
    }
  }
  if (!def) return false;
  for (const auto& c : def->children) {
    if (audio::iequals(c.name, "Video")) {
      out.video_id = int(c.number("id", -1));
    } else if (audio::iequals(c.name, "Audio")) {
      FmvStreamDef::AudioTrack t;
      t.id = int(c.number("id", -1));
      t.lang = c.attr("lang");
      if (!t.lang.empty() || t.id >= 0) out.audio.push_back(std::move(t));
    }
  }
  return out.video_id >= 0 || !out.audio.empty();
}

bool parse_fmv_subtitles(std::string_view xml, std::vector<FmvSubtitleCue>& out) {
  out.clear();
  audio::XmlNode root;
  if (!audio::parse_xml(xml, root, nullptr)) return false;
  const audio::XmlNode* subs = audio::iequals(root.name, "Subtitles") ? &root : root.child("Subtitles");
  if (!subs) return false;
  for (const auto& c : subs->children) {
    const std::string uname = shift::core::upper_ascii(c.name);
    if (uname.rfind("SUBTITLE", 0) != 0) continue;
    FmvSubtitleCue cue;
    cue.index = std::atoi(uname.c_str() + 8);
    cue.start_s = c.number("Start", 0.0);
    if (c.has("End")) {
      cue.end_s = c.number("End", -1.0);
    } else if (c.has("Stop")) {
      cue.end_s = c.number("Stop", -1.0);
    }
    if (c.has("Duration")) {
      cue.duration_s = c.number("Duration", -1.0);
    } else if (c.has("Dur")) {
      cue.duration_s = c.number("Dur", -1.0);
    }
    if (cue.end_s < 0.0 && cue.duration_s > 0.0) {
      cue.end_s = cue.start_s + cue.duration_s;
    }
    out.push_back(cue);
  }
  std::sort(out.begin(), out.end(),
            [](const FmvSubtitleCue& a, const FmvSubtitleCue& b) { return a.start_s < b.start_s; });
  return !out.empty();
}

std::vector<std::string> wrap_fmv_subtitle(std::string_view text, float max_width_px, const ui::TextStyle& ts) {
  std::vector<std::string> lines;
  if (text.empty()) return lines;
  const float limit = std::max(40.0f, max_width_px);
  size_t line_start = 0;
  while (line_start <= text.size()) {
    const size_t nl = text.find('\n', line_start);
    const std::string_view para =
        (nl == std::string_view::npos) ? text.substr(line_start) : text.substr(line_start, nl - line_start);
    wrap_paragraph_line(para, limit, ts, lines);
    if (nl == std::string_view::npos) break;
    line_start = nl + 1;
  }
  return lines;
}

float fmv_veil_alpha(double clock_s, double duration_s, bool loop) {
  if (duration_s < 3.0 || loop) return 0.0f;
  float fade = 0.0f;
  if (clock_s > 0.001 && clock_s < 0.55) fade = std::max(fade, float(1.0 - clock_s / 0.55));
  if (clock_s > duration_s - 0.55) fade = std::max(fade, float((clock_s - (duration_s - 0.55)) / 0.55));
  return std::clamp(fade, 0.0f, 1.0f);
}

double fmv_pll_step_clock(double video_clock_s, double dt_s, double audio_clock_s) {
  const double step_dt = std::clamp(dt_s, 0.0, 0.1);
  const double next = video_clock_s + step_dt;
  const double err = audio_clock_s - next;
  constexpr double kDeadband = 0.040;
  if (std::fabs(err) <= kDeadband) return next;
  if (err > 0.500) return std::max(video_clock_s, audio_clock_s);
  if (err < -0.500) return video_clock_s;
  const double excess = (err > 0.0) ? (err - kDeadband) : (err + kDeadband);
  const bool large_drift = std::fabs(err) > 0.120;
  const double gain = large_drift ? 0.35 : 0.18;
  const double max_corr = std::max(0.001, step_dt * (large_drift ? 0.35 : 0.12));
  const double corr = std::clamp(excess * gain, -max_corr, max_corr);
  return std::max(video_clock_s, next + corr);
}

}  // namespace carview
