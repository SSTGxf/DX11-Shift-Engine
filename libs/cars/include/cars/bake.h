// Turns a car's, wheel's or the shared folder's files into a Bake.
// Spec: FORMAT-CARS (Car members, Materials, Body atlas, Paint, Livery
// masks, Wheels, Brakes, Lights, glass and shadow); AUTOSHOW_REFERENCE
// (Paint colour; Parts and lighting).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "cars/bake_format.h"
#include "cars/database.h"
#include "cars/sources.h"
#include "fh1data/carbin.h"

namespace cars {

// The tyre model every car uses until the tyre choice is known, and the
// tyre archive whose sidewall and tread textures it draws with (the stock
// XKR-S drew TireC with the A textures).
inline constexpr const char* kTyreModel = "tirec";
inline constexpr const char* kTyreTextures = "tirea";

// Spinning-rim blur technique classification (cross-faded with wheel0..3.xds at speed).
enum class BlurRimKind : uint8_t {
  kNone = 0,
  kBlurRim = 1,        // blur_rim
  kChromeBlurRim = 2,  // chrome_blur_rim
  kBlurLip = 3,        // blur_lip
  kChromeBlurLip = 4,  // chrome_blur_lip
};

BlurRimKind classify_blur_rim(std::string_view technique);
bool is_blur_rim_technique(std::string_view technique);

// Per-vertex crush weight (0..1) and 3D HEND3N displacement decoded from
// .carbin damage_flag == 1 blocks and stored in bake::Part::lod_damage /
// lod0_damage (v4). Legacy v3 bakes stored scalar crush weight in
// bake::Vertex::lighting[kCrushWeightLightingChannel]; v4 preserves all 4
// baked .carbin lighting bytes untouched.
inline constexpr size_t kCrushWeightLightingChannel = 3;
inline constexpr float kCrushWeightRefMeters = 0.15f;

// Legacy v3 helper: reads scalar crush weight from lighting[3].
float vertex_crush_weight(const bake::Vertex& v);

// Preferred helper: reads per-vertex crush weight from the Part's v4 damage
// sidecar first, falling back to vertex lighting[3] only when `legacy_v3` is
// true and the sidecar is absent.
float part_vertex_crush_weight(const bake::Part& part, bool lod0, size_t vertex_index,
                               bool legacy_v3 = false);

std::vector<bake::DamageVertex> decode_carbin_damage(const fh1::CarbinPart& part,
                                                     const fh1::CarbinDamageBlock& block,
                                                     size_t vertex_count);

std::vector<float> decode_carbin_crush_weights(const fh1::CarbinPart& part,
                                               const fh1::CarbinDamageBlock& block,
                                               size_t vertex_count);

bake::MaterialClass classify(const std::string& technique, bool transparent, bake::Role role);

struct BakedMannequinStrip {
  std::vector<uint32_t> kept_indices;
  bool stripped = false;
  std::array<float, 3> mannequin_min{0.0f, 0.0f, 0.0f};
  std::array<float, 3> mannequin_max{0.0f, 0.0f, 0.0f};
};

// Detects and removes any disconnected collapsed-UV0 mannequin silhouette baked
// into a traffic car's exterior `seatL` subsection while preserving the real
// seat triangles in the same subsection. `mannequin_min/max` are in pool space.
BakedMannequinStrip strip_baked_traffic_mannequin(const std::vector<bake::Vertex>& pool,
                                                  const std::vector<uint32_t>& indices,
                                                  const std::array<float, 8>& uv_transform);

// Optional install context and tyre overrides for bake_car().
struct BakeCarOptions {
  const Install* install = nullptr;
  std::string tyre_media_override;
  std::string tyre_texture_media_override;
};

// A car: every non-stripped model, every texture, the livery planes and
// mask, and the car's rows (`row` is the Data_Car row used for paint and
// wheels). Notes go to out.car.notes.
bool bake_car(const FolderRef& folder, const CarRow& row, bake::Bake& out, std::string* error,
              const BakeCarOptions& options = {});

// A rim or tyre archive (`tyre` selects the tyre role).
bool bake_wheel(const FolderRef& folder, bool tyre, bake::Bake& out, std::string* error);

// Shared.zip: its textures only.
bool bake_shared(const FolderRef& folder, bake::Bake& out, std::string* error);

// Loads an aftermarket rim or per-car tyre archive on demand from
// <game_root>/media/wheels/<wheel_media>.zip (case-insensitive stem match).
bool load_wheel_from_disc(const std::filesystem::path& game_root, const std::string& wheel_media, bool tyre,
                          bake::Bake& out, std::string* error);

// Loads an upgraded brake rotor or caliper .rmb.carbin from
// <game_root>/media/brakes/ for the given inch size, List_BrakeType ID (1..5),
// and piston count (2/4/6/8).
bool load_brake_model(const std::filesystem::path& game_root, int size_in, int type_id, int pistons, bool is_rotor,
                      bake::Model& out, std::string* error);

// Decodes a 24- or 32-bit TGA (raw or RLE) to RGBA8, top row first.
bool decode_tga(const std::vector<uint8_t>& data, uint32_t& width, uint32_t& height,
                std::vector<uint8_t>& rgba, std::string* error);

}  // namespace cars
