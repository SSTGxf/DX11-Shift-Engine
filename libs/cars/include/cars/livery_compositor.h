// High-throughput 1,000-layer-per-side CPU livery & vinyl compositor with
// analytical vector shapes, racing number plates, custom RGBA stamps, nested
// VinylGroups, Left->Right mirroring, 2-pixel seam-bleed dilation, mip-chain
// generation, preset liveries, and lossless text serialization.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace cars::livery {

inline constexpr size_t kMaxLayersPerSide = 1000;
inline constexpr size_t kVinylSideCount = 6;
inline constexpr size_t kMaxTotalLayers = kMaxLayersPerSide * kVinylSideCount;

enum class VinylSide : uint8_t {
  kTop = 0,
  kLeft = 1,
  kRight = 2,
  kFront = 3,
  kRear = 4,
  kWing = 5,
};

enum class VinylShapeKind : uint8_t {
  kRect = 0,
  kStripe = 1,
  kCircle = 2,
  kRing = 3,
  kTriangle = 4,
  kChevron = 5,
  kStar = 6,
  kChecker = 7,
  kFlame = 8,
  kSunburst = 9,
  kGradient = 10,
  kNumberPlate = 11,
  kCustomStamp = 12,
};

enum class VinylBlendMode : uint8_t {
  kAlpha = 0,
  kAdditive = 1,
  kMultiply = 2,
  kMaskCutout = 3,
};

enum class VinylFinish : uint8_t {
  kGloss = 0,
  kMatte = 1,
  kMetallic = 2,
  kChrome = 3,
};

// Encodes a VinylFinish into the finish_mask byte (0=gloss, 85=matte, 170=metallic, 255=chrome).
constexpr uint8_t vinyl_finish_to_mask_u8(VinylFinish finish) noexcept {
  switch (finish) {
    case VinylFinish::kGloss: return 0u;
    case VinylFinish::kMatte: return 85u;
    case VinylFinish::kMetallic: return 170u;
    case VinylFinish::kChrome: return 255u;
  }
  return 0u;
}

// Normalized top-first UV sub-rectangle [u0..u1] x [v0..v1] for a VinylSide.
struct SideUvRect {
  float u0 = 0.0f;
  float v0 = 0.0f;
  float u1 = 1.0f;
  float v1 = 1.0f;
};

struct VinylLayer {
  VinylSide side = VinylSide::kTop;
  VinylShapeKind shape = VinylShapeKind::kRect;
  VinylBlendMode blend = VinylBlendMode::kAlpha;
  VinylFinish finish = VinylFinish::kGloss;
  float x = 0.5f;  // normalized [0..1] within the side's UV region
  float y = 0.5f;
  float scale_x = 0.2f;
  float scale_y = 0.2f;
  float rotation_deg = 0.0f;
  float skew_x = 0.0f;
  std::array<float, 4> rgba{1.0f, 1.0f, 1.0f, 1.0f};
  int32_t number_value = 0;  // for kNumberPlate: renders crisp 2-digit racing numbers (00..99)
  uint32_t custom_stamp_id = 0;
  bool mirror_x = false;
  bool mirror_y = false;
  bool visible = true;
};

struct VinylGroup {
  std::string name;
  std::vector<VinylLayer> layers;
  // Optional nested child groups stamped recursively with relative local transform.
  float offset_x = 0.0f;
  float offset_y = 0.0f;
  float scale_x = 1.0f;
  float scale_y = 1.0f;
  float rotation_deg = 0.0f;
  std::vector<VinylGroup> child_groups;
};

struct LiveryDocument {
  static constexpr size_t kMaxLayersPerSide = cars::livery::kMaxLayersPerSide;

  std::string name;
  std::array<float, 3> base_paint_rgb{0.82f, 0.12f, 0.12f};
  VinylFinish base_finish = VinylFinish::kMetallic;
  std::vector<VinylLayer> layers;  // up to 1,000 layers per side / 6,000 total
  std::vector<VinylGroup> groups;

  // Appends a layer while enforcing <= kMaxLayersPerSide on layer.side.
  bool add_layer(const VinylLayer& layer);

  // Counts how many layers currently reside on `side`.
  size_t count_layers_on_side(VinylSide side) const;

  // Stamps `group` (and any nested `child_groups`) onto `side` centered at (cx, cy)
  // with scale (sx, sy) and clockwise rotation `rot_deg`. Returns layers added.
  size_t stamp_group(const VinylGroup& group, VinylSide side, float cx, float cy, float sx, float sy,
                     float rot_deg);

  // Mirrors all kLeft layers cleanly onto kRight with mirrored X (1 - x),
  // negated rotation_deg & skew_x, and toggled mirror_x. Returns layers added.
  size_t mirror_side_left_to_right();
};

struct LiveryCanvas {
  uint32_t width = 0;
  uint32_t height = 0;
  // width * height * 4 sRGB straight-alpha RGBA ready for GPU upload into
  // showroom_frag.glsl set=1 binding=2 `livery` sampler.
  std::vector<uint8_t> rgba;
  // width * height per-pixel finish mask (0=gloss, 85=matte, 170=metallic, 255=chrome).
  std::vector<uint8_t> finish_mask;
  uint32_t layers_composited = 0;
  double compose_ms = 0.0;
};

class LiveryCompositor {
 public:
  static constexpr size_t kMaxLayersPerSide = cars::livery::kMaxLayersPerSide;

  LiveryCompositor();

  // Registers an RGBA8 straight-alpha custom stamp referenced by VinylLayer::custom_stamp_id.
  void register_custom_stamp(uint32_t stamp_id, uint32_t w, uint32_t h, std::span<const uint8_t> rgba);

  // Overrides the UV quadrant rectangle for a specific side (e.g. from per-car Masks.xml).
  void set_side_uv_rect(VinylSide side, SideUvRect rect);

  // Returns the default non-overlapping atlas UV quadrant (or full [0..1]^2 when full_uv_mode=true).
  static SideUvRect default_side_uv_rect(VinylSide side, bool full_uv_mode = false) noexcept;

  // Composites all visible layers of `doc` into `out` at `resolution x resolution`.
  // Uses tight per-layer rotated bounding boxes (OBB -> clamped pixel AABB) so
  // compositing 1,000 layers at 1024x1024 completes quickly on CPU.
  // When `apply_seam_bleed` is true, runs 2-pixel seam-bleed dilation around
  // opaque vinyl borders to eliminate UV seam halos and mipmap dark fringing.
  // When `full_uv_mode` is true, projects all sides directly across [0..1]^2 UV space.
  bool composite(const LiveryDocument& doc, uint32_t resolution, LiveryCanvas& out,
                 bool apply_seam_bleed = true, bool full_uv_mode = false) const;

  // Generates a full 2x2 box-filter RGBA mip chain from `base` down to 1x1
  // (level 0 = base resolution, final level = 1x1).
  static std::vector<std::vector<uint8_t>> generate_mip_chain_rgba(const LiveryCanvas& base);

  // Builds built-in preset liveries: "motorsport", "horizon", "gulf".
  static LiveryDocument make_preset_livery(std::string_view preset_name);

  // Deterministic text serialization and parsing for LiveryDocument (including nested VinylGroups).
  static std::string serialize_livery(const LiveryDocument& doc);
  static bool parse_livery(std::string_view text, LiveryDocument& out, std::string* error = nullptr);

 private:
  struct CustomStamp {
    uint32_t width = 0;
    uint32_t height = 0;
    std::vector<uint8_t> rgba;
  };

  std::array<SideUvRect, kVinylSideCount> side_rects_;
  std::unordered_map<uint32_t, CustomStamp> custom_stamps_;
};

}  // namespace cars::livery

namespace cars {
// Convenience re-exports for non-colliding compositor symbols (VinylLayer, VinylGroup,
// and LiveryDocument live in cars::livery to coexist cleanly with cars/livery.h).
using livery::kMaxLayersPerSide;
using livery::LiveryCanvas;
using livery::LiveryCompositor;
using livery::SideUvRect;
using livery::VinylBlendMode;
using livery::VinylFinish;
using livery::VinylShapeKind;
using livery::VinylSide;
}  // namespace cars
