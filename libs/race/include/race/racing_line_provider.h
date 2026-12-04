// Unified Track Spline, Racing Line & Pit-Lane System (ARCH-21).
// Unifies FH1/FH2 OWTM `.owt` splines and FM3/FM4 `MLPDataStart` circuit track
// files (`.geo`, `.irt`, `.seg`, `.pit`) behind a single `IRacingLineProvider`
// consumed by Race AI, 3D Driving Line, Minimap, and Sector Timing.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "race/owt.h"
#include "race/race_line.h"

namespace race {

// Self-describing Turn 10 `MLPDataStart:` binary table (used by FM3/FM4 .geo, .irt, .seg, .pit).
struct MlpField {
  std::string name;
  std::string type;
  uint32_t rows = 0;
  uint32_t cols = 0;
  size_t offset = 0;
  std::vector<float> f32;
  std::vector<int32_t> i32;
  std::vector<uint32_t> u32;
  std::string text;
};

struct MlpDataFile {
  bool big_endian = true;
  std::vector<MlpField> fields;
  std::unordered_map<std::string, size_t> by_name;  // lowercase field name -> index

  const MlpField* find(std::string_view name) const;
};

bool parse_mlp_data(std::span<const uint8_t> bytes, MlpDataFile& out, std::string* error = nullptr);

// Parsed FM3/FM4 sector/corner segment (from `.seg`).
struct TrackSector {
  int32_t start_index = 0;
  int32_t apex_index = 0;
  int32_t end_index = 0;
  int32_t length = 0;
  float peak_curvature = 0.0f;
  int32_t turn_type = 0;
};

// Parsed FM3/FM4 pit-lane splines (from `.pit`).
struct PitLaneData {
  std::string track_name;
  std::vector<std::array<float, 3>> entrance_spline;
  std::vector<std::array<float, 3>> exit_spline;
  std::vector<std::array<float, 3>> pit_in;
  std::vector<std::array<float, 3>> pit_out;
  std::vector<std::array<float, 3>> pit_abort;
  std::vector<std::vector<std::array<float, 3>>> park_in;   // up to 12 pit boxes
  std::vector<std::vector<std::array<float, 3>>> park_out;  // up to 12 pit boxes
  bool valid() const { return !pit_in.empty() || !pit_out.empty(); }
};

// Combined circuit track spline bundle from `.geo` (+ optional `.seg`, `.pit`, `.irt`).
struct MlpCircuitData {
  std::string track_stem;
  bool closed = true;
  AiLineFile line;
  std::vector<std::array<float, 3>> surface_normals;
  std::vector<float> left_curb_chi;
  std::vector<float> right_curb_chi;
  std::vector<TrackSector> sectors;
  PitLaneData pit_lane;
  uint32_t irt_columns = 0;
};

bool parse_mlp_geo(std::span<const uint8_t> geo_bytes, MlpCircuitData& out, std::string* error = nullptr);
bool parse_mlp_seg(std::span<const uint8_t> seg_bytes, std::vector<TrackSector>& out, std::string* error = nullptr);
bool parse_mlp_pit(std::span<const uint8_t> pit_bytes, PitLaneData& out, std::string* error = nullptr);
bool parse_mlp_irt(std::span<const uint8_t> irt_bytes, uint32_t& out_columns, std::string* error = nullptr);

// Loads `<stem>.geo` and optional `<stem>.seg`, `<stem>.pit`, `<stem>.irt` from `tracks_dir`.
bool load_mlp_circuit_bundle(const std::filesystem::path& tracks_dir, std::string_view stem, MlpCircuitData& out,
                             std::string* error = nullptr);

// Title-agnostic track spline / racing line / pit-lane provider (ARCH-21).
class IRacingLineProvider {
 public:
  virtual ~IRacingLineProvider() = default;

  virtual std::string_view format_name() const = 0;
  virtual bool is_closed_circuit() const = 0;
  virtual const AiLineFile& ai_line() const = 0;
  virtual double lap_length_m() const = 0;
  virtual std::span<const TrackSector> sectors() const = 0;
  virtual const PitLaneData* pit_lane() const = 0;

  // Builds a `RaceLine` unrolled for `copies` laps for Race AI & driving-line consumers.
  RaceLine build_unrolled_race_line(const Route* route = nullptr, int copies = 3) const {
    return build_race_line(ai_line(), route, copies);
  }
};

class OwtRacingLineProvider final : public IRacingLineProvider {
 public:
  explicit OwtRacingLineProvider(AiLineFile line) : line_(std::move(line)), length_(centre_length(line_)) {}

  std::string_view format_name() const override { return "OWTM"; }
  bool is_closed_circuit() const override { return line_.closed; }
  const AiLineFile& ai_line() const override { return line_; }
  double lap_length_m() const override { return length_; }
  std::span<const TrackSector> sectors() const override { return {}; }
  const PitLaneData* pit_lane() const override { return nullptr; }

 private:
  AiLineFile line_;
  double length_ = 0.0;
};

class MlpRacingLineProvider final : public IRacingLineProvider {
 public:
  explicit MlpRacingLineProvider(MlpCircuitData data)
      : data_(std::move(data)), length_(centre_length(data_.line)) {}

  std::string_view format_name() const override { return "MLPDataStart"; }
  bool is_closed_circuit() const override { return data_.closed; }
  const AiLineFile& ai_line() const override { return data_.line; }
  double lap_length_m() const override { return length_; }
  std::span<const TrackSector> sectors() const override { return data_.sectors; }
  const PitLaneData* pit_lane() const override { return data_.pit_lane.valid() ? &data_.pit_lane : nullptr; }

  const MlpCircuitData& circuit_data() const { return data_; }

 private:
  MlpCircuitData data_;
  double length_ = 0.0;
};

}  // namespace race
