#include "shift/ui/backdrop_calibration.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <string>

namespace shift::ui {
namespace {

constexpr double kPi = 3.14159265358979323846;

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

struct LabColor {
  double L = 0.0;
  double a = 0.0;
  double b = 0.0;
};

LabColor srgb_to_lab_d65(const std::array<float, 3>& srgb) {
  const double r = static_cast<double>(HdrUiCalibration::srgb_to_linear(srgb[0]));
  const double g = static_cast<double>(HdrUiCalibration::srgb_to_linear(srgb[1]));
  const double b = static_cast<double>(HdrUiCalibration::srgb_to_linear(srgb[2]));

  // IEC 61966-2-1 linear sRGB -> CIE XYZ (D65 illuminant, 2-degree observer).
  const double X = 0.4124564 * r + 0.3575761 * g + 0.1804375 * b;
  const double Y = 0.2126729 * r + 0.7151522 * g + 0.0721750 * b;
  const double Z = 0.0193339 * r + 0.1191920 * g + 0.9503041 * b;

  // D65 reference white tristimulus values.
  constexpr double kXn = 0.95047;
  constexpr double kYn = 1.00000;
  constexpr double kZn = 1.08883;
  constexpr double kEps = 216.0 / 24389.0;
  constexpr double kKappa = 24389.0 / 27.0;

  auto f = [](double t) -> double {
    return (t > kEps) ? std::cbrt(t) : ((kKappa * t + 16.0) / 116.0);
  };

  const double fx = f(X / kXn);
  const double fy = f(Y / kYn);
  const double fz = f(Z / kZn);

  LabColor lab{};
  lab.L = 116.0 * fy - 16.0;
  lab.a = 500.0 * (fx - fy);
  lab.b = 200.0 * (fy - fz);
  return lab;
}

}  // namespace

float BackdropBlurProfile::scaled_radius_px(float viewport_h) const {
  if (!(viewport_h > 0.0f) || !(radius_px_720p > 0.0f)) return 0.0f;
  return radius_px_720p * (viewport_h / 720.0f);
}

float BackdropBlurProfile::fade_alpha(float elapsed_s, bool entering) const {
  return evaluate_fade_alpha(elapsed_s, entering ? fade_in_s : fade_out_s, entering);
}

float evaluate_fade_alpha(float elapsed_s, float duration_s, bool entering) {
  if (!(duration_s > 0.0f)) return entering ? 1.0f : 0.0f;
  const float t = std::clamp(elapsed_s / duration_s, 0.0f, 1.0f);
  const float smooth = t * t * (3.0f - 2.0f * t);
  return entering ? smooth : (1.0f - smooth);
}

BackdropBlurProfile backdrop_blur_profile(std::string_view title_id, BackdropOverlayKind kind) {
  const std::string id = lower_ascii(title_id);
  const int k = static_cast<int>(kind);

  // Per-title curated blur radius (720p px), RGBA tint, desaturation, and fade timing.
  if (id == "fh1") {
    switch (kind) {
      case BackdropOverlayKind::kPause:   return {4.5f, {0.06f, 0.05f, 0.07f, 0.34f}, 0.25f, 0.16f, 0.12f};
      case BackdropOverlayKind::kOptions: return {5.0f, {0.07f, 0.06f, 0.08f, 0.40f}, 0.30f, 0.18f, 0.12f};
      case BackdropOverlayKind::kStats:   return {4.0f, {0.06f, 0.06f, 0.07f, 0.32f}, 0.22f, 0.16f, 0.12f};
      case BackdropOverlayKind::kPopup:   return {6.0f, {0.04f, 0.03f, 0.05f, 0.46f}, 0.35f, 0.14f, 0.10f};
      case BackdropOverlayKind::kMap:     return {1.5f, {0.05f, 0.06f, 0.08f, 0.18f}, 0.10f, 0.18f, 0.14f};
    }
  }
  if (id == "fh2") {
    // Mediterranean frosted glass: broader blur radius, cool cyan-slate translucent tint.
    switch (kind) {
      case BackdropOverlayKind::kPause:   return {7.5f, {0.08f, 0.14f, 0.20f, 0.38f}, 0.28f, 0.22f, 0.15f};
      case BackdropOverlayKind::kOptions: return {8.0f, {0.09f, 0.15f, 0.22f, 0.42f}, 0.32f, 0.22f, 0.15f};
      case BackdropOverlayKind::kStats:   return {7.0f, {0.08f, 0.14f, 0.19f, 0.36f}, 0.26f, 0.20f, 0.14f};
      case BackdropOverlayKind::kPopup:   return {9.0f, {0.06f, 0.12f, 0.18f, 0.48f}, 0.38f, 0.18f, 0.12f};
      case BackdropOverlayKind::kMap:     return {2.0f, {0.07f, 0.13f, 0.19f, 0.20f}, 0.12f, 0.24f, 0.16f};
    }
  }
  if (id == "fm3") {
    // Motorsport silver/graphite presentation: tight, crisp optical blur.
    switch (kind) {
      case BackdropOverlayKind::kPause:   return {4.0f, {0.08f, 0.09f, 0.11f, 0.36f}, 0.20f, 0.13f, 0.10f};
      case BackdropOverlayKind::kOptions: return {4.5f, {0.09f, 0.10f, 0.12f, 0.40f}, 0.24f, 0.14f, 0.10f};
      case BackdropOverlayKind::kStats:   return {3.5f, {0.08f, 0.09f, 0.10f, 0.30f}, 0.18f, 0.13f, 0.10f};
      case BackdropOverlayKind::kPopup:   return {5.5f, {0.05f, 0.06f, 0.08f, 0.48f}, 0.30f, 0.12f, 0.09f};
      case BackdropOverlayKind::kMap:     return {1.2f, {0.07f, 0.08f, 0.10f, 0.16f}, 0.08f, 0.15f, 0.11f};
    }
  }
  if (id == "fm4") {
    // Clean studio slate presentation: medium depth blur with subtle cool-slate veil.
    switch (kind) {
      case BackdropOverlayKind::kPause:   return {5.2f, {0.07f, 0.09f, 0.12f, 0.38f}, 0.24f, 0.15f, 0.11f};
      case BackdropOverlayKind::kOptions: return {5.8f, {0.08f, 0.10f, 0.13f, 0.42f}, 0.28f, 0.16f, 0.11f};
      case BackdropOverlayKind::kStats:   return {4.6f, {0.07f, 0.09f, 0.11f, 0.34f}, 0.20f, 0.15f, 0.11f};
      case BackdropOverlayKind::kPopup:   return {6.5f, {0.05f, 0.06f, 0.09f, 0.50f}, 0.34f, 0.14f, 0.10f};
      case BackdropOverlayKind::kMap:     return {1.6f, {0.06f, 0.08f, 0.10f, 0.18f}, 0.10f, 0.16f, 0.12f};
    }
  }

  // Neutral fallback profile (e.g. demo_arcade or custom title).
  static constexpr BackdropBlurProfile kFallback[5] = {
      {4.5f, {0.05f, 0.07f, 0.10f, 0.35f}, 0.22f, 0.16f, 0.12f},
      {5.0f, {0.06f, 0.08f, 0.11f, 0.40f}, 0.26f, 0.16f, 0.12f},
      {4.0f, {0.05f, 0.07f, 0.10f, 0.32f}, 0.20f, 0.16f, 0.12f},
      {6.0f, {0.04f, 0.05f, 0.08f, 0.46f}, 0.32f, 0.14f, 0.10f},
      {1.5f, {0.05f, 0.06f, 0.09f, 0.18f}, 0.10f, 0.18f, 0.12f},
  };
  return kFallback[std::clamp(k, 0, 4)];
}

// ---- HdrUiCalibration ----

float HdrUiCalibration::clamp_paper_white_nits(float nits) {
  if (!std::isfinite(nits)) return kDefaultPaperWhiteNits;
  return std::clamp(nits, kMinPaperWhiteNits, kMaxPaperWhiteNits);
}

float HdrUiCalibration::scrgb_scale(float paper_white_nits) {
  return clamp_paper_white_nits(paper_white_nits) / kSdrReferenceNits;
}

float HdrUiCalibration::srgb_to_linear(float c) {
  const float x = std::clamp(c, 0.0f, 1.0f);
  if (x <= 0.04045f) return x / 12.92f;
  return std::pow((x + 0.055f) / 1.055f, 2.4f);
}

float HdrUiCalibration::linear_to_srgb(float c) {
  const float x = std::clamp(c, 0.0f, 1.0f);
  if (x <= 0.0031308f) return x * 12.92f;
  return 1.055f * std::pow(x, 1.0f / 2.4f) - 0.055f;
}

std::array<float, 3> HdrUiCalibration::srgb_to_linear(const std::array<float, 3>& srgb) {
  return {srgb_to_linear(srgb[0]), srgb_to_linear(srgb[1]), srgb_to_linear(srgb[2])};
}

std::array<float, 3> HdrUiCalibration::linear_to_srgb(const std::array<float, 3>& lin) {
  return {linear_to_srgb(lin[0]), linear_to_srgb(lin[1]), linear_to_srgb(lin[2])};
}

std::array<float, 3> HdrUiCalibration::rec709_to_rec2020(const std::array<float, 3>& rgb709) {
  const double r = static_cast<double>(rgb709[0]);
  const double g = static_cast<double>(rgb709[1]);
  const double b = static_cast<double>(rgb709[2]);
  return {
      static_cast<float>(0.6274038959 * r + 0.3292830384 * g + 0.0433130657 * b),
      static_cast<float>(0.0690972894 * r + 0.9195403951 * g + 0.0113623156 * b),
      static_cast<float>(0.0163914389 * r + 0.0880133079 * g + 0.8955952532 * b),
  };
}

std::array<float, 3> HdrUiCalibration::rec2020_to_rec709(const std::array<float, 3>& rgb2020) {
  const double r = static_cast<double>(rgb2020[0]);
  const double g = static_cast<double>(rgb2020[1]);
  const double b = static_cast<double>(rgb2020[2]);
  return {
      static_cast<float>( 1.6604910021 * r - 0.5876411388 * g - 0.0728498633 * b),
      static_cast<float>(-0.1245504745 * r + 1.1328998971 * g - 0.0083494226 * b),
      static_cast<float>(-0.0181507634 * r - 0.1005788980 * g + 1.1187296614 * b),
  };
}

float HdrUiCalibration::pq_encode_nits(float nits) {
  constexpr double m1 = 2610.0 / 16384.0;
  constexpr double m2 = (2523.0 / 4096.0) * 128.0;
  constexpr double c1 = 3424.0 / 4096.0;
  constexpr double c2 = (2413.0 / 4096.0) * 32.0;
  constexpr double c3 = (2392.0 / 4096.0) * 32.0;
  const double y = std::clamp(static_cast<double>(nits) / static_cast<double>(kPqMaxNits), 0.0, 1.0);
  if (y <= 0.0) return 0.0f;
  const double p = std::pow(y, m1);
  const double code = std::pow((c1 + c2 * p) / (1.0 + c3 * p), m2);
  return static_cast<float>(std::clamp(code, 0.0, 1.0));
}

float HdrUiCalibration::pq_decode_nits(float code) {
  constexpr double m1 = 2610.0 / 16384.0;
  constexpr double m2 = (2523.0 / 4096.0) * 128.0;
  constexpr double c1 = 3424.0 / 4096.0;
  constexpr double c2 = (2413.0 / 4096.0) * 32.0;
  constexpr double c3 = (2392.0 / 4096.0) * 32.0;
  const double e = std::clamp(static_cast<double>(code), 0.0, 1.0);
  if (e <= 0.0) return 0.0f;
  const double p = std::pow(e, 1.0 / m2);
  const double num = std::max(p - c1, 0.0);
  const double den = std::max(c2 - c3 * p, 1e-12);
  const double y = std::pow(num / den, 1.0 / m1);
  return static_cast<float>(std::clamp(y * static_cast<double>(kPqMaxNits), 0.0, static_cast<double>(kPqMaxNits)));
}

std::array<float, 3> HdrUiCalibration::encode_ui_scrgb(const std::array<float, 3>& srgb) const {
  const float scale = scrgb_scale(paper_white_nits);
  const auto lin = srgb_to_linear(srgb);
  return {lin[0] * scale, lin[1] * scale, lin[2] * scale};
}

std::array<float, 3> HdrUiCalibration::decode_ui_scrgb(const std::array<float, 3>& scrgb) const {
  const float inv_scale = 1.0f / scrgb_scale(paper_white_nits);
  return linear_to_srgb({scrgb[0] * inv_scale, scrgb[1] * inv_scale, scrgb[2] * inv_scale});
}

std::array<float, 3> HdrUiCalibration::encode_ui_pq(const std::array<float, 3>& srgb) const {
  const float pw = clamp_paper_white_nits(paper_white_nits);
  const auto lin709 = srgb_to_linear(srgb);
  const auto lin2020 = rec709_to_rec2020(lin709);
  return {
      pq_encode_nits(std::max(0.0f, lin2020[0]) * pw),
      pq_encode_nits(std::max(0.0f, lin2020[1]) * pw),
      pq_encode_nits(std::max(0.0f, lin2020[2]) * pw),
  };
}

std::array<float, 3> HdrUiCalibration::decode_ui_pq(const std::array<float, 3>& pq) const {
  const float inv_pw = 1.0f / clamp_paper_white_nits(paper_white_nits);
  const std::array<float, 3> lin2020{
      pq_decode_nits(pq[0]) * inv_pw,
      pq_decode_nits(pq[1]) * inv_pw,
      pq_decode_nits(pq[2]) * inv_pw,
  };
  const auto lin709 = rec2020_to_rec709(lin2020);
  return linear_to_srgb(lin709);
}

// Exact Sharma, Wu, Dalal (2005) CIEDE2000 perceptual difference formula (kL = kC = kH = 1).
double delta_e_2000(const std::array<float, 3>& srgb_a, const std::array<float, 3>& srgb_b) {
  const LabColor lab1 = srgb_to_lab_d65(srgb_a);
  const LabColor lab2 = srgb_to_lab_d65(srgb_b);

  const double C1 = std::hypot(lab1.a, lab1.b);
  const double C2 = std::hypot(lab2.a, lab2.b);
  const double Cbar = 0.5 * (C1 + C2);
  const double Cbar7 = std::pow(Cbar, 7.0);
  constexpr double kPow25_7 = 6103515625.0;  // 25^7
  const double G = 0.5 * (1.0 - std::sqrt(Cbar7 / (Cbar7 + kPow25_7)));

  const double a1p = (1.0 + G) * lab1.a;
  const double a2p = (1.0 + G) * lab2.a;
  const double C1p = std::hypot(a1p, lab1.b);
  const double C2p = std::hypot(a2p, lab2.b);

  auto hue_deg = [](double ap, double bp) -> double {
    if (std::fabs(ap) < 1e-12 && std::fabs(bp) < 1e-12) return 0.0;
    double h = std::atan2(bp, ap) * (180.0 / kPi);
    if (h < 0.0) h += 360.0;
    return h;
  };
  const double h1p = hue_deg(a1p, lab1.b);
  const double h2p = hue_deg(a2p, lab2.b);

  const double dLp = lab2.L - lab1.L;
  const double dCp = C2p - C1p;

  double dhp = 0.0;
  const double Cprod = C1p * C2p;
  if (Cprod > 1e-12) {
    const double dh = h2p - h1p;
    if (std::fabs(dh) <= 180.0) dhp = dh;
    else if (dh > 180.0) dhp = dh - 360.0;
    else dhp = dh + 360.0;
  }
  const double dHp = 2.0 * std::sqrt(Cprod) * std::sin((0.5 * dhp) * (kPi / 180.0));

  const double Lbarp = 0.5 * (lab1.L + lab2.L);
  const double Cbarp = 0.5 * (C1p + C2p);

  double Hbarp = h1p + h2p;
  if (Cprod > 1e-12) {
    if (std::fabs(h1p - h2p) <= 180.0) Hbarp = 0.5 * (h1p + h2p);
    else if (h1p + h2p < 360.0) Hbarp = 0.5 * (h1p + h2p + 360.0);
    else Hbarp = 0.5 * (h1p + h2p - 360.0);
  }

  constexpr double kDegToRad = kPi / 180.0;
  const double T = 1.0 - 0.17 * std::cos((Hbarp - 30.0) * kDegToRad) +
                   0.24 * std::cos((2.0 * Hbarp) * kDegToRad) +
                   0.32 * std::cos((3.0 * Hbarp + 6.0) * kDegToRad) -
                   0.20 * std::cos((4.0 * Hbarp - 63.0) * kDegToRad);

  const double dTheta = 30.0 * std::exp(-std::pow((Hbarp - 275.0) / 25.0, 2.0));
  const double Cbarp7 = std::pow(Cbarp, 7.0);
  const double RC = 2.0 * std::sqrt(Cbarp7 / (Cbarp7 + kPow25_7));

  const double L50_sq = (Lbarp - 50.0) * (Lbarp - 50.0);
  const double SL = 1.0 + (0.015 * L50_sq) / std::sqrt(20.0 + L50_sq);
  const double SC = 1.0 + 0.045 * Cbarp;
  const double SH = 1.0 + 0.015 * Cbarp * T;
  const double RT = -std::sin(2.0 * dTheta * kDegToRad) * RC;

  const double termL = dLp / SL;
  const double termC = dCp / SC;
  const double termH = dHp / SH;
  const double sq = termL * termL + termC * termC + termH * termH + RT * termC * termH;
  return std::sqrt(std::max(0.0, sq));
}

}  // namespace shift::ui
