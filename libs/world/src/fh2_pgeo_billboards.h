// Emits FH2/Anthem .pgeo tree billboard batches (Layers::kBillboard) from decoded
// PgeoTile trailing 40-byte records, coalesced by atlas texture record ID.
#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>

#include "fh1data/placements.h"
#include "world/world_backend.h"

namespace world {

struct PgeoBillboardCollector {
  std::unordered_map<uint32_t, size_t> batch_by_tex;
  std::vector<WorldVisualBatch> batches;
  size_t emitted_sprites = 0;

  void append_tile(const fh1::PgeoTile& tile, const fh1::PvsObjectTable& pvs_table, double focus_x, double focus_z,
                   double max_radius_m);
  void flush_into(std::vector<WorldVisualBatch>& out_batches);
};

}  // namespace world
