// Forza Motorsport 3 Performance Prediction MLP (`carperfpred.bin`), PI.xml Benchmarks,
// Manufacturer-Discounted Upgrade Shop (with Swaps & Quick Upgrade), and Tuning Store (FM3-29).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "cars/physics.h"
#include "drive/from_physics.h"
#include "drive/motorsport_sim.h"
#include "drive/vehicle.h"
#include "games/fm3/fm3_calendar.h"
#include "games/fm3/fm3_progression.h"
#include "garage/garage.h"
#include "garage/pi_calc.h"
#include "shift/vfs/vfs.h"

namespace shift::games::fm3 {

// Exact binary layout of Media/AI/PerfPrediction/carperfpred.bin (7,297 bytes).
struct Fm3CarPerfPredModel {
  static constexpr size_t kHeaderWords = 13;
  static constexpr size_t kHeaderBytes = kHeaderWords * 4;  // 52 B
  static constexpr size_t kHyperparamBytes = 2 * 8;         // 16 B
  static constexpr size_t kFooterStatCount = 12;
  static constexpr size_t kFooterBytes = 1 + kFooterStatCount * 8;  // 97 B
  static constexpr uint32_t kDefaultWeightCount = 891;
  static constexpr size_t kExpectedRetailBytes = kHeaderBytes + kHyperparamBytes + 4 + kDefaultWeightCount * 8 +
                                                 kFooterBytes;  // 7,297 B

  uint32_t version = 1;
  uint32_t net_type = 1;
  uint32_t input_dim = 18;
  uint32_t output_dim = 1;
  uint32_t hidden_layers = 2;
  uint32_t total_layers = 3;
  uint32_t h0_size = 30;
  uint32_t h1_size = 10;
  uint32_t out_size = 1;
  uint32_t weight_layers = 3;
  uint32_t in0_size = 18;
  uint32_t in1_size = 30;
  uint32_t in2_size = 10;

  std::array<double, 2> hyperparams{0.0, 0.0};
  std::vector<double> weights;  // 891 doubles for 18->30->10->1 dense MLP
  uint8_t has_stats = 0;
  std::array<double, kFooterStatCount> footer_stats{};

  bool valid() const;
  size_t expected_weight_count() const;

  static Fm3CarPerfPredModel make_synthetic();
};

bool parse_car_perf_pred(std::span<const uint8_t> bytes, Fm3CarPerfPredModel& out, std::string* err = nullptr);
std::vector<uint8_t> serialize_car_perf_pred(const Fm3CarPerfPredModel& model);

// Evaluates the dense 18->30->10->1 MLP (tanh hidden activations, linear output).
double predict_car_perf(const Fm3CarPerfPredModel& model, std::span<const double> features);

// Derives a normalized 18-dimensional feature vector from vehicle params & stats.
std::array<double, 18> build_perf_pred_features(const drive::CarParams& params, const garage::CarStats& stats);

// Loads Media/Physics/PI.xml (or media/physics.zip member PI.xml) from VFS.
bool load_fm3_pi_config_from_vfs(const shift::vfs::VirtualFileSystem& vfs, garage::PiConfig& out,
                                 std::string* err = nullptr);

// Canonical 11-band FM3 class table (F, E, D, C, B, A, S, R3, R2, R1, U).
std::vector<garage::ClassBand> default_fm3_class_bands();
std::string fm3_class_name(int class_id, const std::vector<garage::ClassBand>& bands);

// Full FM3 PI + class + benchmark metrics.
struct Fm3BenchmarkStats {
  garage::PiResult pi;
  std::string class_label;
  double time_0_60_s = 0.0;
  double time_0_100_s = 0.0;
  double quarter_mile_s = 0.0;
  double quarter_mile_trap_mph = 0.0;
  double top_speed_mph = 0.0;
  double brake_60_0_m = 0.0;
  double brake_60_0_ft = 0.0;
  double lat_g_60 = 0.0;
  double lat_g_120 = 0.0;
  double mlp_perf_score = 0.0;
  bool has_mlp_score = false;
};

Fm3BenchmarkStats compute_fm3_benchmarks(const drive::CarParams& params, const cars::CarPhysics& phys,
                                         const garage::PiConfig& pi_cfg, const std::vector<garage::ClassBand>& bands,
                                         const Fm3CarPerfPredModel* mlp = nullptr,
                                         const cars::CarPhysics* stock_phys = nullptr,
                                         const cars::PhysicsSettings* settings = nullptr);

// -----------------------------------------------------------------------------
// FM3 Upgrade Shop (Manufacturer Affinity Discounts, Swaps & Quick Upgrade)
// -----------------------------------------------------------------------------

struct Fm3SyntheticUpgradePart {
  cars::PartRow part;
  std::string column;
  int shown_pi_delta = 0;
  double raw_pi_delta = 0.0;
};

struct Fm3QuickUpgradeStep {
  cars::PartRow part;
  std::string column;
  int64_t discounted_cost = 0;
  int shown_pi_after = 0;
};

struct Fm3QuickUpgradePlan {
  bool ok = false;
  int target_class_id = 0;
  int start_shown_pi = 0;
  int end_shown_pi = 0;
  int discount_percent = 0;
  int64_t total_cost = 0;
  std::vector<Fm3QuickUpgradeStep> steps;
  std::string message;
};

class Fm3UpgradeShop {
 public:
  // Quotes an upgrade part's price after FM3 Manufacturer Affinity discount (0..100%).
  int64_t quote_part_price(int64_t base_price, int64_t make_id, int64_t car_id, const Fm3ProgressionSystem& prog,
                           const Fm3CareerCatalog& catalog) const;

  // Installs a part (including Engine=0, Drivetrain=1, Aspiration=24..28 swaps) applying
  // FM3 Manufacturer Affinity discounts. Uses garage::fit_part_full when `db` is supplied.
  garage::FitResult install_part(garage::Garage& g, int64_t garage_id, int64_t make_id, const cars::PartRow& part,
                                 const char* column, const Fm3ProgressionSystem& prog, const Fm3CareerCatalog& catalog,
                                 int64_t& credits, const cars::PartsDb* db = nullptr,
                                 const cars::PhysicsSettings* phys_settings = nullptr,
                                 const garage::PiConfig* pi_cfg = nullptr,
                                 const std::vector<garage::ClassBand>* bands = nullptr,
                                 garage::PiResult* pi_out = nullptr) const;

  // Quick Upgrade planner/applier over a real PartsDb (uses FM3 Manufacturer Affinity discount).
  garage::AutoUpgradePlan plan_quick_upgrade(const garage::Garage& g, const cars::PartsDb& db, int64_t garage_id,
                                             int64_t make_id, int target_class_id, const Fm3ProgressionSystem& prog,
                                             const Fm3CareerCatalog& catalog, const cars::PhysicsSettings& phys_settings,
                                             const garage::PiConfig& pi_cfg,
                                             const std::vector<garage::ClassBand>& bands) const;

  bool apply_quick_upgrade(garage::Garage& g, const cars::PartsDb& db, int64_t garage_id, int64_t make_id,
                           const garage::AutoUpgradePlan& plan, const Fm3ProgressionSystem& prog,
                           const Fm3CareerCatalog& catalog, int64_t& credits,
                           const cars::PhysicsSettings& phys_settings, const garage::PiConfig& pi_cfg,
                           const std::vector<garage::ClassBand>& bands, std::string* message = nullptr) const;

  // Lightweight Quick Upgrade planner/applier over synthetic upgrade parts (for CI / no-PartsDb sessions).
  Fm3QuickUpgradePlan plan_quick_upgrade_synthetic(const garage::Garage& g, int64_t garage_id, int64_t make_id,
                                                   int target_class_id,
                                                   std::span<const Fm3SyntheticUpgradePart> available_parts,
                                                   const Fm3ProgressionSystem& prog, const Fm3CareerCatalog& catalog,
                                                   const std::vector<garage::ClassBand>& bands) const;

  bool apply_quick_upgrade_synthetic(garage::Garage& g, int64_t garage_id, int64_t make_id,
                                     const Fm3QuickUpgradePlan& plan, const Fm3ProgressionSystem& prog,
                                     const Fm3CareerCatalog& catalog, int64_t& credits,
                                     const std::vector<garage::ClassBand>& bands, std::string* message = nullptr) const;
};

// -----------------------------------------------------------------------------
// FM3 Tuning Store (MotorsportTuning <-> CarTune + Live Benchmarks + Persistence)
// -----------------------------------------------------------------------------

struct Fm3NamedTune {
  std::string name;
  int64_t car_id = 0;
  std::string description;
  drive::MotorsportTuning tuning{};
};

class Fm3TuningStore {
 public:
  static std::filesystem::path tunes_directory(const std::filesystem::path& state_root);
  static std::string sanitize_tune_name(std::string_view name);

  // Bidirectional conversion between drive::MotorsportTuning and drive::CarTune.
  static drive::CarTune to_car_tune(const drive::MotorsportTuning& mt,
                                    std::span<const Fm3TuningOption> options = {});
  static drive::MotorsportTuning from_car_tune(const drive::CarTune& ct,
                                               std::span<const Fm3TuningOption> options = {});

  // Applies `tuning` to a copy of `base_params` and recomputes FM3 PI + benchmark stats live.
  static Fm3BenchmarkStats recalculate_benchmarks(const drive::CarParams& base_params, const cars::CarPhysics& phys,
                                                  const drive::MotorsportTuning& tuning, const garage::PiConfig& pi_cfg,
                                                  const std::vector<garage::ClassBand>& bands,
                                                  const Fm3CarPerfPredModel* mlp = nullptr);

  static std::string serialize_named_tune(const Fm3NamedTune& setup);
  static bool parse_named_tune(std::string_view text, Fm3NamedTune& out, std::string* err = nullptr);

  bool save_setup(const std::filesystem::path& state_root, const Fm3NamedTune& setup,
                  std::string* err = nullptr) const;
  bool load_setup(const std::filesystem::path& state_root, std::string_view name, Fm3NamedTune& out,
                  std::string* err = nullptr) const;
  std::vector<std::string> list_setups(const std::filesystem::path& state_root) const;
  bool delete_setup(const std::filesystem::path& state_root, std::string_view name, std::string* err = nullptr) const;
};

}  // namespace shift::games::fm3
