// Per-title GPU backdrop blur profiles & HDR UI paper-white calibration (UI-09).
// Headless C++20 with zero Vulkan, SDL, or game-specific runtime dependencies.
#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace shift::ui {

enum class BackdropOverlayKind : uint8_t {
  kPause = 0,
  kOptions = 1,
  kStats = 2,
  kPopup = 3,
  kMap = 4,
};

// Resolution-scaled backdrop blur & tint specification for pause/options/stats/popup/map overlays.
struct BackdropBlurProfile {
  float radius_px_720p = 4.0f;
  std::array<float, 4> tint_rgba{0.05f, 0.05f, 0.07f, 0.35f};
  float desat = 0.25f;
  float fade_in_s = 0.16f;
  float fade_out_s = 0.12f;

  // Scales the authored 720p blur radius proportionally to the active viewport height.
  float scaled_radius_px(float viewport_h) const;

  // Evaluates smooth entry/exit fade alpha for this profile's configured duration.
  float fade_alpha(float elapsed_s, bool entering) const;
};

// Smooth cubic ease-in-out fade alpha in [0, 1] for an overlay entering or exiting.
float evaluate_fade_alpha(float elapsed_s, float duration_s, bool entering);

// Resolves the authored backdrop blur profile for title ("fh1", "fh2", "fm3", "fm4")
// and overlay kind. Unknown titles return a clean neutral default profile.
BackdropBlurProfile backdrop_blur_profile(std::string_view title_id, BackdropOverlayKind kind);

// Reference HDR UI paper-white calibration & chromaticity-preserving scRGB / ST 2084 PQ math.
struct HdrUiCalibration {
  static constexpr float kMinPaperWhiteNits = 80.0f;
  static constexpr float kMaxPaperWhiteNits = 400.0f;
  static constexpr float kSdrReferenceNits = 80.0f;
  static constexpr float kDefaultPaperWhiteNits = 203.0f;
  static constexpr float kPqMaxNits = 10000.0f;

  float paper_white_nits = kDefaultPaperWhiteNits;

  static float clamp_paper_white_nits(float nits);
  static float scrgb_scale(float paper_white_nits);

  // IEC 61966-2-1 sRGB transfer function & inverse.
  static float srgb_to_linear(float c);
  static float linear_to_srgb(float c);
  static std::array<float, 3> srgb_to_linear(const std::array<float, 3>& srgb);
  static std::array<float, 3> linear_to_srgb(const std::array<float, 3>& lin);

  // ITU-R BT.709 <-> BT.2020 linear primary conversion matrices.
  static std::array<float, 3> rec709_to_rec2020(const std::array<float, 3>& rgb709);
  static std::array<float, 3> rec2020_to_rec709(const std::array<float, 3>& rgb2020);

  // SMPTE ST 2084 (PQ) perceptual quantizer encoding & decoding in absolute nits [0..10000].
  static float pq_encode_nits(float nits);
  static float pq_decode_nits(float code);

  // Encodes an SDR sRGB UI color [0..1] into linear scRGB scaled to paper_white_nits
  // while preserving exact CIE xy chromaticity, and decodes back to sRGB.
  std::array<float, 3> encode_ui_scrgb(const std::array<float, 3>& srgb) const;
  std::array<float, 3> decode_ui_scrgb(const std::array<float, 3>& scrgb) const;

  // Encodes an SDR sRGB UI color [0..1] into BT.2020 ST 2084 PQ [0..1] at paper_white_nits
  // while preserving chromaticity, and decodes back to sRGB.
  std::array<float, 3> encode_ui_pq(const std::array<float, 3>& srgb) const;
  std::array<float, 3> decode_ui_pq(const std::array<float, 3>& pq) const;
};

// Exact CIEDE2000 perceptual color difference (Sharma, Wu, Dalal 2005) between two sRGB colors in [0..1].
double delta_e_2000(const std::array<float, 3>& srgb_a, const std::array<float, 3>& srgb_b);

}  // namespace shift::ui
