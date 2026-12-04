// Unified World & Track Architecture (ARCH-17..ARCH-20).
// Abstracts open-world streaming maps (FH1 Colorado, FH2 Anthem) and closed-circuit
// tracks (FM3/FM4 Laguna Seca, Maple Valley, Le Mans, etc.) behind IWorldBackend
// and ICollisionWorld (backed by SIMD BVH8 drive::MeshGround).
#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "drive/mesh_ground.h"
#include "fh1data/collision.h"
#include "fh1data/hex_pvs.h"
#include "fh1data/rmb.h"
#include "shift/vfs/vfs.h"

namespace world {

enum class WorldKind : uint8_t {
  kOpenWorld = 0,
  kCircuit = 1,
  kPointToPoint = 2,
};

// Parameterized descriptor for any ForzaTech 360 open world or circuit track (ARCH-18/19).
struct WorldManifest {
  std::string game_id;
  std::string world_name;       // e.g. "colorado", "anthem", "lagunaseca"
  std::string ribbon_name = "ribbon_00";
  WorldKind kind = WorldKind::kOpenWorld;
  std::string bin_zip_vpath;
  std::string col_vpath;
  std::string pvs_vpath;
  std::string hex_vpath;
  std::string track_settings_vpath;
  std::string mlp_stem;         // e.g. "LagunaSeca_00"
  std::array<float, 3> default_spawn{0.0f, 1.0f, 0.0f};
  float default_heading_rad = 0.0f;
};

WorldManifest make_fh1_colorado_manifest();
WorldManifest make_fh2_anthem_manifest();
WorldManifest make_fm3_circuit_manifest(std::string_view track_name, std::string_view ribbon = "ribbon_00");

// Static baked lighting parsed from FM3/FM4 TrackSettings.xml (ARCH-23).
struct CircuitTrackLighting {
  float skybox_height_offset = 0.0f;
  std::array<float, 3> ambient_rgb{0.25f, 0.25f, 0.25f};
  std::array<float, 3> sh_top_rgb{0.35f, 0.35f, 0.35f};
  std::array<float, 3> sh_bottom_rgb{0.05f, 0.05f, 0.05f};
  std::array<float, 3> sh_dir_rgb{0.90f, 0.86f, 0.75f};
  bool parsed = false;
};

bool parse_track_settings_xml(std::string_view xml, CircuitTrackLighting& out);

// Renderable world/track triangle batch decoded from .rmb.bin or collision mesh.
struct WorldTriangle {
  std::array<float, 3> a{}, b{}, c{};
  std::array<float, 3> normal{0.0f, 1.0f, 0.0f};
  std::array<float, 3> color{0.45f, 0.45f, 0.48f};
  uint8_t surface = 0;
};

struct WorldBounds {
  std::array<float, 3> min_pt{0.0f, 0.0f, 0.0f};
  std::array<float, 3> max_pt{0.0f, 0.0f, 0.0f};
  bool valid = false;
};

// Title-agnostic collision query interface (ARCH-17).
class ICollisionWorld {
 public:
  virtual ~ICollisionWorld() = default;
  virtual const drive::Ground* ground() const = 0;
  virtual size_t triangle_count() const = 0;
  virtual bool sample_height(double x, double z, double& out_y, int* out_surface = nullptr) const = 0;
};

// Title-agnostic world/track backend interface (ARCH-17).
class IWorldBackend {
 public:
  virtual ~IWorldBackend() = default;

  virtual WorldKind kind() const = 0;
  virtual const WorldManifest& manifest() const = 0;
  virtual bool loaded() const = 0;
  virtual const ICollisionWorld& collision() const = 0;
  virtual const WorldBounds& bounds() const = 0;
  virtual const CircuitTrackLighting& lighting() const = 0;
  virtual std::span<const WorldTriangle> scenery_triangles() const = 0;
  virtual std::string summary() const = 0;
};

// Concrete BVH8-backed collision world.
class MeshCollisionWorld final : public ICollisionWorld {
 public:
  void build_from_tiles(const std::vector<fh1::FizTile>& tiles);
  void build_flat_fallback(float half_extent = 500.0f, float y = 0.0f);

  const drive::Ground* ground() const override { return mesh_.get(); }
  size_t triangle_count() const override { return mesh_ ? mesh_->triangle_count() : 0; }
  bool sample_height(double x, double z, double& out_y, int* out_surface = nullptr) const override;

 private:
  std::unique_ptr<drive::MeshGround> mesh_;
};

// Parameterized ForzaTech 360 Open-World backend (FH1 Colorado & FH2 Anthem, ARCH-18).
class OpenWorldBackend final : public IWorldBackend {
 public:
  // Loads open-world metadata (.col lattice, .hex HEXY grid, .pvs header, and optional
  // collision tiles around `focus_x, focus_z` within `radius_m`) directly from shift_vfs.
  bool open_from_vfs(const shift::vfs::VirtualFileSystem& vfs, const WorldManifest& manifest,
                     double focus_x = 0.0, double focus_z = 0.0, double radius_m = 450.0,
                     std::string* error = nullptr);

  WorldKind kind() const override { return WorldKind::kOpenWorld; }
  const WorldManifest& manifest() const override { return manifest_; }
  bool loaded() const override { return loaded_; }
  const ICollisionWorld& collision() const override { return collision_; }
  const WorldBounds& bounds() const override { return bounds_; }
  const CircuitTrackLighting& lighting() const override { return lighting_; }
  std::span<const WorldTriangle> scenery_triangles() const override { return scenery_; }
  std::string summary() const override;

  const fh1::ColIndex& col_index() const { return col_index_; }
  const fh1data::HexGrid& hex_grid() const { return hex_grid_; }
  uint32_t fpvs_version() const { return fpvs_version_; }
  size_t loaded_fiz_tiles() const { return loaded_tiles_; }

 private:
  WorldManifest manifest_;
  bool loaded_ = false;
  fh1::ColIndex col_index_;
  fh1data::HexGrid hex_grid_;
  uint32_t fpvs_version_ = 0;
  size_t loaded_tiles_ = 0;
  MeshCollisionWorld collision_;
  WorldBounds bounds_;
  CircuitTrackLighting lighting_;
  std::vector<WorldTriangle> scenery_;
};

// ForzaTech 360 Circuit-Track backend (FM3 & FM4, ARCH-19 & ARCH-20).
class CircuitTrackBackend final : public IWorldBackend {
 public:
  // Loads a complete FM3/FM4 circuit track from shift_vfs:
  //   - monolithic per-ribbon `.col` -> SIMD BVH8 collision mesh
  //   - `TrackSettings.xml` -> static SH lighting
  //   - `.pvs` -> FPVS version header
  //   - up to `max_rmb_models` `.rmb.bin` scenery meshes from `bin.zip` (0 = all)
  bool open_from_vfs(const shift::vfs::VirtualFileSystem& vfs, const WorldManifest& manifest,
                     size_t max_rmb_models = 96, std::string* error = nullptr);

  WorldKind kind() const override { return WorldKind::kCircuit; }
  const WorldManifest& manifest() const override { return manifest_; }
  bool loaded() const override { return loaded_; }
  const ICollisionWorld& collision() const override { return collision_; }
  const WorldBounds& bounds() const override { return bounds_; }
  const CircuitTrackLighting& lighting() const override { return lighting_; }
  std::span<const WorldTriangle> scenery_triangles() const override { return scenery_; }
  std::string summary() const override;

  const fh1::ColIndex& col_index() const { return col_index_; }
  uint32_t fpvs_version() const { return fpvs_version_; }
  size_t col_tile_count() const { return col_tiles_.size(); }
  size_t rmb_models_loaded() const { return rmb_loaded_; }

 private:
  WorldManifest manifest_;
  bool loaded_ = false;
  fh1::ColIndex col_index_;
  std::vector<fh1::FizTile> col_tiles_;
  uint32_t fpvs_version_ = 0;
  size_t rmb_loaded_ = 0;
  MeshCollisionWorld collision_;
  WorldBounds bounds_;
  CircuitTrackLighting lighting_;
  std::vector<WorldTriangle> scenery_;
};

}  // namespace world
