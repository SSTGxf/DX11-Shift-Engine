#include "games/fm3/fm3_tuning_pi.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <locale>
#include <sstream>

#include "drive/save.h"

namespace shift::games::fm3 {
namespace {

constexpr double kMsToMph = 2.2369362920544025;
constexpr double kMetersToFeet = 3.280839895013123;
constexpr double kQuarterMileM = 402.336;

uint32_t read_be32(std::span<const uint8_t> b, size_t off) {
  return (uint32_t(b[off]) << 24) | (uint32_t(b[off + 1]) << 16) | (uint32_t(b[off + 2]) << 8) |
         uint32_t(b[off + 3]);
}

uint64_t read_be64(std::span<const uint8_t> b, size_t off) {
  return (uint64_t(read_be32(b, off)) << 32) | uint64_t(read_be32(b, off + 4));
}

double read_be_f64(std::span<const uint8_t> b, size_t off) {
  const uint64_t bits = read_be64(b, off);
  double v = 0.0;
  std::memcpy(&v, &bits, sizeof(v));
  return v;
}

void push_be32(std::vector<uint8_t>& out, uint32_t v) {
  out.push_back(static_cast<uint8_t>((v >> 24) & 0xFFu));
  out.push_back(static_cast<uint8_t>((v >> 16) & 0xFFu));
  out.push_back(static_cast<uint8_t>((v >> 8) & 0xFFu));
  out.push_back(static_cast<uint8_t>(v & 0xFFu));
}

void push_be_f64(std::vector<uint8_t>& out, double v) {
  uint64_t bits = 0;
  std::memcpy(&bits, &v, sizeof(bits));
  push_be32(out, static_cast<uint32_t>((bits >> 32) & 0xFFFFFFFFu));
  push_be32(out, static_cast<uint32_t>(bits & 0xFFFFFFFFu));
}

// Simulates straight-line standing quarter-mile ET and trap speed from CarParams & CarStats.
std::pair<double, double> simulate_quarter_mile(const drive::CarParams& p, const garage::CarStats& stats) {
  const double mass = std::max(500.0, p.mass);
  const double power_w = std::max(40000.0, stats.peak_power_kw * 1000.0);
  const double top_v = std::max(30.0, stats.top_speed_ms > 1.0 ? stats.top_speed_ms : 65.0);
  const double grip_mu = (p.layout == drive::CarParams::Layout::kAll)
                             ? 1.15
                             : (p.layout == drive::CarParams::Layout::kRear ? 0.98 : 0.85);
  const double drag_c = (p.aero_drag_long > 0.0)
                            ? (p.aero_drag_long + p.aero_part_drag_front + p.aero_part_drag_rear)
                            : std::max(0.15, p.drag_quadratic);
  const double df_c = std::max(0.0, p.aero_df_front + p.aero_df_rear + p.aero_part_df_front + p.aero_part_df_rear);
  const double final_drive_factor = std::clamp(p.final_drive / 3.70, 0.75, 1.35);

  double dist = 0.0;
  double v = 0.5;
  double t = 0.0;
  constexpr double dt = 0.01;
  while (dist < kQuarterMileM && t < 35.0) {
    const double downforce = df_c * v * v;
    const double f_traction = grip_mu * (mass * 9.81 + downforce);
    const double f_engine = (power_w / std::max(3.5, v)) * (0.90 + 0.10 * final_drive_factor);
    const double f_drive = std::min(f_traction, f_engine);
    const double f_drag = drag_c * v * v + 180.0;
    const double a = std::max(0.0, (f_drive - f_drag) / mass);
    v = std::min(top_v, v + a * dt);
    dist += v * dt;
    t += dt;
  }
  return {t, v * kMsToMph};
}

bool is_aspiration_enum(int part_enum) {
  return part_enum == 24 || part_enum == 25 || part_enum == 26 || part_enum == 27 || part_enum == 28;
}

}  // namespace

bool Fm3CarPerfPredModel::valid() const {
  if (input_dim == 0 || output_dim == 0 || total_layers == 0 || weight_layers == 0) return false;
  if (weights.empty() || weights.size() != expected_weight_count()) return false;
  return true;
}

size_t Fm3CarPerfPredModel::expected_weight_count() const {
  if (total_layers == 3 && weight_layers == 3) {
    return size_t(h0_size) * (size_t(in0_size) + 1) + size_t(h1_size) * (size_t(in1_size) + 1) +
           size_t(out_size) * (size_t(in2_size) + 1);
  }
  return weights.size();
}

Fm3CarPerfPredModel Fm3CarPerfPredModel::make_synthetic() {
  Fm3CarPerfPredModel m;
  m.version = 1;
  m.net_type = 1;
  m.input_dim = 18;
  m.output_dim = 1;
  m.hidden_layers = 2;
  m.total_layers = 3;
  m.h0_size = 30;
  m.h1_size = 10;
  m.out_size = 1;
  m.weight_layers = 3;
  m.in0_size = 18;
  m.in1_size = 30;
  m.in2_size = 10;
  m.hyperparams = {0.01, 0.90};
  m.weights.resize(kDefaultWeightCount, 0.0);
  // Deterministic small non-zero weights producing smooth positive performance scores.
  for (size_t i = 0; i < m.weights.size(); ++i) {
    const double s = static_cast<double>((i % 19) + 1) * 0.015;
    m.weights[i] = ((i % 3) == 0) ? s : (s * 0.5);
  }
  m.has_stats = 1;
  for (size_t i = 0; i < kFooterStatCount; ++i) {
    m.footer_stats[i] = 0.05 * static_cast<double>(i + 1);
  }
  return m;
}

bool parse_car_perf_pred(std::span<const uint8_t> bytes, Fm3CarPerfPredModel& out, std::string* err) {
  out = Fm3CarPerfPredModel{};
  const size_t min_bytes = Fm3CarPerfPredModel::kHeaderBytes + Fm3CarPerfPredModel::kHyperparamBytes + 4 +
                           Fm3CarPerfPredModel::kFooterBytes;
  if (bytes.size() < min_bytes) {
    if (err) *err = "carperfpred.bin too short (" + std::to_string(bytes.size()) + " bytes)";
    return false;
  }

  std::array<uint32_t, Fm3CarPerfPredModel::kHeaderWords> hdr{};
  for (size_t i = 0; i < Fm3CarPerfPredModel::kHeaderWords; ++i) {
    hdr[i] = read_be32(bytes, i * 4);
  }
  out.version = hdr[0];
  out.net_type = hdr[1];
  out.input_dim = hdr[2];
  out.output_dim = hdr[3];
  out.hidden_layers = hdr[4];
  out.total_layers = hdr[5];
  out.h0_size = hdr[6];
  out.h1_size = hdr[7];
  out.out_size = hdr[8];
  out.weight_layers = hdr[9];
  out.in0_size = hdr[10];
  out.in1_size = hdr[11];
  out.in2_size = hdr[12];

  if (out.version != 1 || out.input_dim == 0 || out.output_dim == 0 || out.total_layers != 3 ||
      out.weight_layers != 3) {
    if (err) *err = "carperfpred.bin unsupported header architecture";
    return false;
  }

  size_t off = Fm3CarPerfPredModel::kHeaderBytes;
  out.hyperparams[0] = read_be_f64(bytes, off);
  out.hyperparams[1] = read_be_f64(bytes, off + 8);
  off += Fm3CarPerfPredModel::kHyperparamBytes;

  const uint32_t weight_count = read_be32(bytes, off);
  off += 4;

  const size_t expected_total = off + size_t(weight_count) * 8 + Fm3CarPerfPredModel::kFooterBytes;
  if (bytes.size() != expected_total) {
    if (err) {
      *err = "carperfpred.bin byte size mismatch: got " + std::to_string(bytes.size()) + ", expected " +
             std::to_string(expected_total);
    }
    return false;
  }

  out.weights.resize(weight_count);
  for (uint32_t i = 0; i < weight_count; ++i) {
    out.weights[i] = read_be_f64(bytes, off);
    off += 8;
  }

  out.has_stats = bytes[off++];
  for (size_t i = 0; i < Fm3CarPerfPredModel::kFooterStatCount; ++i) {
    out.footer_stats[i] = read_be_f64(bytes, off);
    off += 8;
  }

  if (!out.valid()) {
    if (err) *err = "carperfpred.bin weight count does not match layer dimensions";
    return false;
  }
  return true;
}

std::vector<uint8_t> serialize_car_perf_pred(const Fm3CarPerfPredModel& model) {
  std::vector<uint8_t> out;
  out.reserve(Fm3CarPerfPredModel::kHeaderBytes + Fm3CarPerfPredModel::kHyperparamBytes + 4 +
              model.weights.size() * 8 + Fm3CarPerfPredModel::kFooterBytes);

  push_be32(out, model.version);
  push_be32(out, model.net_type);
  push_be32(out, model.input_dim);
  push_be32(out, model.output_dim);
  push_be32(out, model.hidden_layers);
  push_be32(out, model.total_layers);
  push_be32(out, model.h0_size);
  push_be32(out, model.h1_size);
  push_be32(out, model.out_size);
  push_be32(out, model.weight_layers);
  push_be32(out, model.in0_size);
  push_be32(out, model.in1_size);
  push_be32(out, model.in2_size);

  push_be_f64(out, model.hyperparams[0]);
  push_be_f64(out, model.hyperparams[1]);
  push_be32(out, static_cast<uint32_t>(model.weights.size()));
  for (double w : model.weights) push_be_f64(out, w);

  out.push_back(model.has_stats);
  for (double s : model.footer_stats) push_be_f64(out, s);
  return out;
}

double predict_car_perf(const Fm3CarPerfPredModel& model, std::span<const double> features) {
  if (!model.valid() || features.size() < model.in0_size) return 0.0;

  std::vector<double> x0(model.in0_size, 0.0);
  for (size_t i = 0; i < model.in0_size; ++i) {
    x0[i] = std::isfinite(features[i]) ? features[i] : 0.0;
  }

  size_t w_idx = 0;
  auto eval_layer = [&](const std::vector<double>& in, uint32_t out_dim, bool apply_tanh) {
    std::vector<double> y(out_dim, 0.0);
    const size_t in_dim = in.size();
    for (uint32_t j = 0; j < out_dim; ++j) {
      double acc = 0.0;
      for (size_t k = 0; k < in_dim; ++k) {
        acc += model.weights[w_idx++] * in[k];
      }
      // Bias weight per neuron.
      acc += model.weights[w_idx++];
      y[j] = apply_tanh ? std::tanh(acc) : acc;
    }
    return y;
  };

  const auto h0 = eval_layer(x0, model.h0_size, true);
  const auto h1 = eval_layer(h0, model.h1_size, true);
  const auto out = eval_layer(h1, model.out_size, false);
  return (out.empty() || !std::isfinite(out[0])) ? 0.0 : out[0];
}

std::array<double, 18> build_perf_pred_features(const drive::CarParams& params, const garage::CarStats& stats) {
  const double mass = std::max(400.0, params.mass);
  const double pwr_to_wt = (stats.peak_power_kw * 1000.0) / mass;
  const double trq_to_wt = stats.peak_torque_nm / mass;
  const double df_total =
      params.aero_df_front + params.aero_df_rear + params.aero_part_df_front + params.aero_part_df_rear;
  const double drag_total =
      (params.aero_drag_long > 0.0)
          ? (params.aero_drag_long + params.aero_part_drag_front + params.aero_part_drag_rear)
          : params.drag_quadratic;
  const double gear_span = (!params.gears.empty() && params.gears.back() > 1e-4)
                               ? (params.gears.front() / params.gears.back())
                               : 3.5;

  return {
      std::clamp(pwr_to_wt / 500.0, 0.0, 2.0),
      std::clamp(trq_to_wt / 1.0, 0.0, 2.0),
      std::clamp(mass / 2500.0, 0.0, 2.0),
      std::clamp(stats.weight_dist_front, 0.2, 0.8),
      std::clamp(stats.top_speed_ms / 110.0, 0.0, 2.0),
      std::clamp(stats.time_0_60_s / 15.0, 0.0, 2.0),
      std::clamp(stats.time_0_100_s / 30.0, 0.0, 2.0),
      std::clamp(stats.brake_60_0_m / 60.0, 0.0, 2.0),
      std::clamp(stats.lat_g_60 / 2.0, 0.0, 2.0),
      std::clamp(stats.lat_g_120 / 2.5, 0.0, 2.0),
      std::clamp(df_total / 5.0, 0.0, 2.0),
      std::clamp(drag_total / 1.5, 0.0, 2.0),
      std::clamp(params.final_drive / 6.0, 0.0, 2.0),
      std::clamp(gear_span / 6.0, 0.0, 2.0),
      std::clamp(params.lat_compound_scale / 2.0, 0.0, 2.0),
      (params.layout == drive::CarParams::Layout::kAll) ? 1.0
                                                        : (params.layout == drive::CarParams::Layout::kRear ? 0.5 : 0.0),
      std::clamp(stats.speed_rating / 10.0, 0.0, 1.0),
      std::clamp(stats.handling_rating / 10.0, 0.0, 1.0),
  };
}

bool load_fm3_pi_config_from_vfs(const shift::vfs::VirtualFileSystem& vfs, garage::PiConfig& out, std::string* err) {
  std::vector<uint8_t> bytes;
  bool found = vfs.read_file("Media/Physics/PI.xml", bytes, nullptr) ||
               vfs.read_file("media/physics/pi.xml", bytes, nullptr);
  if (!found) {
    found = vfs.read_nested_member("media/physics.zip", "PI.xml", bytes, nullptr);
  }
  if (!found) {
    if (err) *err = "Media/Physics/PI.xml not found in VFS";
    return false;
  }
  const std::string_view xml(reinterpret_cast<const char*>(bytes.data()), bytes.size());
  return garage::parse_pi_xml(xml, out, err);
}

std::vector<garage::ClassBand> default_fm3_class_bands() {
  return {
      {0.200, 200.0, "F"},
      {0.275, 275.0, "E"},
      {0.350, 350.0, "D"},
      {0.425, 425.0, "C"},
      {0.500, 500.0, "B"},
      {0.600, 600.0, "A"},
      {0.700, 700.0, "S"},
      {0.800, 800.0, "R3"},
      {0.875, 875.0, "R2"},
      {0.998, 998.0, "R1"},
      {1.000, 999.0, "U"},
  };
}

std::string fm3_class_name(int class_id, const std::vector<garage::ClassBand>& bands) {
  if (class_id >= 0 && static_cast<size_t>(class_id) < bands.size() && !bands[size_t(class_id)].name.empty()) {
    return bands[size_t(class_id)].name;
  }
  const auto def = default_fm3_class_bands();
  if (class_id >= 0 && static_cast<size_t>(class_id) < def.size()) return def[size_t(class_id)].name;
  return "U";
}

Fm3BenchmarkStats compute_fm3_benchmarks(const drive::CarParams& params, const cars::CarPhysics& phys,
                                         const garage::PiConfig& pi_cfg, const std::vector<garage::ClassBand>& bands,
                                         const Fm3CarPerfPredModel* mlp, const cars::CarPhysics* stock_phys,
                                         const cars::PhysicsSettings* settings) {
  Fm3BenchmarkStats out;
  const auto active_bands = bands.empty() ? default_fm3_class_bands() : bands;

  if (settings != nullptr && !phys.values.empty()) {
    out.pi = garage::compute_pi(phys, *settings, pi_cfg, active_bands, stock_phys);
  } else {
    out.pi.stats = garage::compute_car_stats(params, phys);
    out.pi.lap_time_s = garage::simulate_pi_lap(params, phys.values.empty() ? nullptr : &phys, pi_cfg);
    out.pi.raw_lap_pi = garage::lap_time_to_pi(out.pi.lap_time_s, pi_cfg);
    out.pi.raw_pi = out.pi.raw_lap_pi;
    out.pi.class_id = garage::class_of(out.pi.raw_pi, active_bands);
    out.pi.shown_pi = garage::shown_index(out.pi.raw_pi, active_bands);
  }

  out.class_label = fm3_class_name(out.pi.class_id, active_bands);
  out.time_0_60_s = out.pi.stats.time_0_60_s;
  out.time_0_100_s = out.pi.stats.time_0_100_s;
  out.top_speed_mph = out.pi.stats.top_speed_ms * kMsToMph;
  out.brake_60_0_m = out.pi.stats.brake_60_0_m;
  out.brake_60_0_ft = out.pi.stats.brake_60_0_m * kMetersToFeet;
  out.lat_g_60 = out.pi.stats.lat_g_60;
  out.lat_g_120 = out.pi.stats.lat_g_120;

  const auto [qm_et, qm_trap_mph] = simulate_quarter_mile(params, out.pi.stats);
  out.quarter_mile_s = qm_et;
  out.quarter_mile_trap_mph = qm_trap_mph;

  if (mlp && mlp->valid()) {
    const auto feats = build_perf_pred_features(params, out.pi.stats);
    out.mlp_perf_score = predict_car_perf(*mlp, feats);
    out.has_mlp_score = true;
  }
  return out;
}

// -----------------------------------------------------------------------------
// Fm3UpgradeShop
// -----------------------------------------------------------------------------

int64_t Fm3UpgradeShop::quote_part_price(int64_t base_price, int64_t make_id, int64_t car_id,
                                         const Fm3ProgressionSystem& prog, const Fm3CareerCatalog& catalog) const {
  const int disc = prog.part_discount_percent(make_id, car_id, catalog);
  return garage::discounted_price(base_price, disc);
}

garage::FitResult Fm3UpgradeShop::install_part(garage::Garage& g, int64_t garage_id, int64_t make_id,
                                               const cars::PartRow& part, const char* column,
                                               const Fm3ProgressionSystem& prog, const Fm3CareerCatalog& catalog,
                                               int64_t& credits, const cars::PartsDb* db,
                                               const cars::PhysicsSettings* phys_settings,
                                               const garage::PiConfig* pi_cfg,
                                               const std::vector<garage::ClassBand>* bands,
                                               garage::PiResult* pi_out) const {
  const garage::Car* car = g.find(garage_id);
  const int64_t car_id = car ? car->car_id : 0;
  const int disc = prog.part_discount_percent(make_id, car_id, catalog);

  if (db && db->is_open()) {
    return garage::fit_part_full(g, *db, garage_id, part, column, disc, credits, phys_settings, pi_cfg, bands, pi_out);
  }

  garage::FitResult res = garage::fit_part(g, garage_id, part, column, disc, credits);
  if (res.ok) {
    if (garage::Car* mut_car = g.find(garage_id)) {
      // Handle engine (0), drivetrain (1), and forced-induction (24..28) swaps cleanly without PartsDb.
      if (is_aspiration_enum(part.part_enum)) {
        static constexpr std::array<const char*, 5> kAspCols{"Aspiration", "SingleTurbo", "TwinTurbo",
                                                             "SuperchargerCSC", "SuperchargerDSC"};
        for (const char* asp_col : kAspCols) {
          if (std::string_view(asp_col) != std::string_view(column)) {
            mut_car->slots[asp_col] = -1;
          }
        }
        res.rekeyed = true;
      } else if (part.part_enum == 0 || part.part_enum == 1) {
        res.rekeyed = true;
      }
    }
  }
  return res;
}

garage::AutoUpgradePlan Fm3UpgradeShop::plan_quick_upgrade(const garage::Garage& g, const cars::PartsDb& db,
                                                           int64_t garage_id, int64_t make_id, int target_class_id,
                                                           const Fm3ProgressionSystem& prog,
                                                           const Fm3CareerCatalog& catalog,
                                                           const cars::PhysicsSettings& phys_settings,
                                                           const garage::PiConfig& pi_cfg,
                                                           const std::vector<garage::ClassBand>& bands) const {
  const garage::Car* car = g.find(garage_id);
  const int disc = prog.part_discount_percent(make_id, car ? car->car_id : 0, catalog);
  return garage::plan_auto_upgrade(g, db, garage_id, target_class_id, disc, phys_settings, pi_cfg, bands);
}

bool Fm3UpgradeShop::apply_quick_upgrade(garage::Garage& g, const cars::PartsDb& db, int64_t garage_id, int64_t make_id,
                                         const garage::AutoUpgradePlan& plan, const Fm3ProgressionSystem& prog,
                                         const Fm3CareerCatalog& catalog, int64_t& credits,
                                         const cars::PhysicsSettings& phys_settings, const garage::PiConfig& pi_cfg,
                                         const std::vector<garage::ClassBand>& bands, std::string* message) const {
  const garage::Car* car = g.find(garage_id);
  const int disc = prog.part_discount_percent(make_id, car ? car->car_id : 0, catalog);
  return garage::apply_auto_upgrade(g, db, garage_id, plan, disc, credits, phys_settings, pi_cfg, bands, message);
}

Fm3QuickUpgradePlan Fm3UpgradeShop::plan_quick_upgrade_synthetic(
    const garage::Garage& g, int64_t garage_id, int64_t make_id, int target_class_id,
    std::span<const Fm3SyntheticUpgradePart> available_parts, const Fm3ProgressionSystem& prog,
    const Fm3CareerCatalog& catalog, const std::vector<garage::ClassBand>& bands) const {
  Fm3QuickUpgradePlan plan;
  const garage::Car* car = g.find(garage_id);
  if (!car) {
    plan.message = "garage car not found";
    return plan;
  }
  const auto active_bands = bands.empty() ? default_fm3_class_bands() : bands;
  const int clamped_cls = std::clamp(target_class_id, 0, static_cast<int>(active_bands.size()) - 1);
  const int target_ceiling_pi = static_cast<int>(std::llround(active_bands[size_t(clamped_cls)].shown_max));
  const int target_floor_pi =
      (clamped_cls > 0) ? (static_cast<int>(std::llround(active_bands[size_t(clamped_cls - 1)].shown_max)) + 1) : 100;

  plan.target_class_id = clamped_cls;
  plan.start_shown_pi = garage::shown_index(car->performance_index, active_bands);
  plan.end_shown_pi = plan.start_shown_pi;
  plan.discount_percent = prog.part_discount_percent(make_id, car->car_id, catalog);

  // Greedy selection by highest PI gain per slot without exceeding target class ceiling.
  std::vector<Fm3SyntheticUpgradePart> sorted(available_parts.begin(), available_parts.end());
  std::sort(sorted.begin(), sorted.end(), [](const Fm3SyntheticUpgradePart& a, const Fm3SyntheticUpgradePart& b) {
    if (a.shown_pi_delta != b.shown_pi_delta) return a.shown_pi_delta > b.shown_pi_delta;
    return a.part.price < b.part.price;
  });

  std::map<std::string, int64_t> chosen_columns;
  int current_pi = plan.start_shown_pi;
  for (const auto& cand : sorted) {
    if (cand.shown_pi_delta <= 0) continue;
    if (chosen_columns.count(cand.column)) continue;
    if (current_pi + cand.shown_pi_delta > target_ceiling_pi) continue;

    const bool owned = g.owns_part(garage_id, cand.part.part_enum, cand.part.id);
    const int64_t cost = owned ? 0 : garage::discounted_price(cand.part.price, plan.discount_percent);
    current_pi += cand.shown_pi_delta;
    chosen_columns[cand.column] = cand.part.id;
    plan.total_cost += cost;
    plan.steps.push_back(Fm3QuickUpgradeStep{cand.part, cand.column, cost, current_pi});
    if (current_pi >= target_ceiling_pi) break;
  }

  plan.end_shown_pi = current_pi;
  plan.ok = (!plan.steps.empty() && current_pi >= target_floor_pi && current_pi <= target_ceiling_pi) ||
            (plan.start_shown_pi >= target_floor_pi && plan.start_shown_pi <= target_ceiling_pi);
  plan.message = plan.ok ? ("Planned Quick Upgrade to " + fm3_class_name(clamped_cls, active_bands) + " " +
                            std::to_string(plan.end_shown_pi))
                         : "Unable to reach target FM3 class with available parts";
  return plan;
}

bool Fm3UpgradeShop::apply_quick_upgrade_synthetic(garage::Garage& g, int64_t garage_id, int64_t make_id,
                                                   const Fm3QuickUpgradePlan& plan, const Fm3ProgressionSystem& prog,
                                                   const Fm3CareerCatalog& catalog, int64_t& credits,
                                                   const std::vector<garage::ClassBand>& bands,
                                                   std::string* message) const {
  if (!plan.ok) {
    if (message) *message = plan.message;
    return false;
  }
  if (credits < plan.total_cost) {
    if (message) *message = "insufficient credits for Quick Upgrade";
    return false;
  }
  for (const auto& st : plan.steps) {
    const auto fit = install_part(g, garage_id, make_id, st.part, st.column.c_str(), prog, catalog, credits);
    if (!fit.ok) {
      if (message) *message = "failed installing Quick Upgrade part " + st.column;
      return false;
    }
  }
  if (garage::Car* car = g.find(garage_id)) {
    const auto active_bands = bands.empty() ? default_fm3_class_bands() : bands;
    const int cls = std::clamp(plan.target_class_id, 0, static_cast<int>(active_bands.size()) - 1);
    const double raw_lo = (cls > 0) ? active_bands[size_t(cls - 1)].raw_max : 0.0;
    const double raw_hi = active_bands[size_t(cls)].raw_max;
    const double shown_lo = (cls > 0) ? active_bands[size_t(cls - 1)].shown_max : 100.0;
    const double shown_hi = active_bands[size_t(cls)].shown_max;
    const double t =
        (shown_hi > shown_lo) ? std::clamp((double(plan.end_shown_pi) - shown_lo) / (shown_hi - shown_lo), 0.0, 1.0)
                              : 1.0;
    car->performance_index = raw_lo + t * (raw_hi - raw_lo);
    car->class_id = cls;
  }
  if (message) *message = plan.message;
  return true;
}

// -----------------------------------------------------------------------------
// Fm3TuningStore
// -----------------------------------------------------------------------------

std::filesystem::path Fm3TuningStore::tunes_directory(const std::filesystem::path& state_root) {
  return state_root / "games" / "fm3" / "tunes";
}

std::string Fm3TuningStore::sanitize_tune_name(std::string_view name) {
  std::string out;
  out.reserve(name.size());
  for (unsigned char c : name) {
    if (std::isalnum(c) || c == '-' || c == '_') {
      out.push_back(static_cast<char>(std::tolower(c)));
    } else if (c == ' ') {
      out.push_back('_');
    }
  }
  if (out.empty()) out = "setup";
  return out;
}

drive::CarTune Fm3TuningStore::to_car_tune(const drive::MotorsportTuning& mt,
                                           std::span<const Fm3TuningOption> /*options*/) {
  drive::CarTune ct;
  ct.front_tire_pressure_psi = std::clamp(mt.tyre_psi_front, 15.0, 55.0);
  ct.rear_tire_pressure_psi = std::clamp(mt.tyre_psi_rear, 15.0, 55.0);
  ct.final_drive = std::clamp(mt.final_drive, 2.20, 6.10);
  for (size_t i = 0; i < mt.gears.size(); ++i) ct.gears[i] = mt.gears[i];
  ct.front_camber_deg = std::clamp(mt.camber_front_deg, -5.0, 5.0);
  ct.rear_camber_deg = std::clamp(mt.camber_rear_deg, -5.0, 5.0);
  ct.front_toe_deg = std::clamp(mt.toe_front_deg, -5.0, 5.0);
  ct.rear_toe_deg = std::clamp(mt.toe_rear_deg, -5.0, 5.0);
  ct.front_caster_deg = std::clamp(mt.caster_deg, 1.0, 7.0);
  ct.front_arb = std::clamp((mt.arb_front - 1.0) / 64.0, 0.0, 1.0);
  ct.rear_arb = std::clamp((mt.arb_rear - 1.0) / 64.0, 0.0, 1.0);
  ct.front_spring = std::clamp((mt.spring_front_n_per_mm - 20.0) / 280.0, 0.0, 1.0);
  ct.rear_spring = std::clamp((mt.spring_rear_n_per_mm - 20.0) / 280.0, 0.0, 1.0);
  ct.front_ride_height = std::clamp((mt.ride_height_front_m + 0.06) / 0.12, 0.0, 1.0);
  ct.rear_ride_height = std::clamp((mt.ride_height_rear_m + 0.06) / 0.12, 0.0, 1.0);
  ct.front_rebound = std::clamp((mt.rebound_front - 1.0) / 19.0, 0.0, 1.0);
  ct.rear_rebound = std::clamp((mt.rebound_rear - 1.0) / 19.0, 0.0, 1.0);
  ct.front_bump = std::clamp((mt.bump_front - 1.0) / 19.0, 0.0, 1.0);
  ct.rear_bump = std::clamp((mt.bump_rear - 1.0) / 19.0, 0.0, 1.0);
  ct.front_downforce = std::clamp(mt.downforce_front_n / 1500.0, 0.0, 1.0);
  ct.rear_downforce = std::clamp(mt.downforce_rear_n / 2000.0, 0.0, 1.0);
  ct.brake_balance = std::clamp(mt.brake_balance_front, 0.0, 1.0);
  ct.brake_pressure = std::clamp(mt.brake_pressure_scale, 0.5, 2.0);
  ct.rear_diff_accel = std::clamp(mt.diff_accel_rear, 0.0, 1.0);
  ct.rear_diff_decel = std::clamp(mt.diff_decel_rear, 0.0, 1.0);
  ct.center_diff_split = std::clamp(mt.diff_center_split, 0.0, 1.0);
  return ct;
}

drive::MotorsportTuning Fm3TuningStore::from_car_tune(const drive::CarTune& ct,
                                                      std::span<const Fm3TuningOption> /*options*/) {
  drive::MotorsportTuning mt;
  if (ct.front_tire_pressure_psi > 0.0) mt.tyre_psi_front = std::clamp(ct.front_tire_pressure_psi, 15.0, 55.0);
  if (ct.rear_tire_pressure_psi > 0.0) mt.tyre_psi_rear = std::clamp(ct.rear_tire_pressure_psi, 15.0, 55.0);
  if (ct.final_drive > 0.0) mt.final_drive = std::clamp(ct.final_drive, 2.20, 6.10);
  for (size_t i = 0; i < mt.gears.size(); ++i) {
    if (ct.gears[i] > 0.0) mt.gears[i] = ct.gears[i];
  }
  if (ct.front_camber_deg > -90.0) mt.camber_front_deg = std::clamp(ct.front_camber_deg, -5.0, 5.0);
  if (ct.rear_camber_deg > -90.0) mt.camber_rear_deg = std::clamp(ct.rear_camber_deg, -5.0, 5.0);
  if (ct.front_toe_deg > -90.0) mt.toe_front_deg = std::clamp(ct.front_toe_deg, -5.0, 5.0);
  if (ct.rear_toe_deg > -90.0) mt.toe_rear_deg = std::clamp(ct.rear_toe_deg, -5.0, 5.0);
  if (ct.front_caster_deg > -90.0) mt.caster_deg = std::clamp(ct.front_caster_deg, 1.0, 7.0);
  if (ct.front_arb >= 0.0) mt.arb_front = 1.0 + std::clamp(ct.front_arb, 0.0, 1.0) * 64.0;
  if (ct.rear_arb >= 0.0) mt.arb_rear = 1.0 + std::clamp(ct.rear_arb, 0.0, 1.0) * 64.0;
  if (ct.front_spring >= 0.0) mt.spring_front_n_per_mm = 20.0 + std::clamp(ct.front_spring, 0.0, 1.0) * 280.0;
  if (ct.rear_spring >= 0.0) mt.spring_rear_n_per_mm = 20.0 + std::clamp(ct.rear_spring, 0.0, 1.0) * 280.0;
  if (ct.front_ride_height >= 0.0) mt.ride_height_front_m = -0.06 + std::clamp(ct.front_ride_height, 0.0, 1.0) * 0.12;
  if (ct.rear_ride_height >= 0.0) mt.ride_height_rear_m = -0.06 + std::clamp(ct.rear_ride_height, 0.0, 1.0) * 0.12;
  if (ct.front_rebound >= 0.0) mt.rebound_front = 1.0 + std::clamp(ct.front_rebound, 0.0, 1.0) * 19.0;
  if (ct.rear_rebound >= 0.0) mt.rebound_rear = 1.0 + std::clamp(ct.rear_rebound, 0.0, 1.0) * 19.0;
  if (ct.front_bump >= 0.0) mt.bump_front = 1.0 + std::clamp(ct.front_bump, 0.0, 1.0) * 19.0;
  if (ct.rear_bump >= 0.0) mt.bump_rear = 1.0 + std::clamp(ct.rear_bump, 0.0, 1.0) * 19.0;
  if (ct.front_downforce >= 0.0) mt.downforce_front_n = std::clamp(ct.front_downforce, 0.0, 1.0) * 1500.0;
  if (ct.rear_downforce >= 0.0) mt.downforce_rear_n = std::clamp(ct.rear_downforce, 0.0, 1.0) * 2000.0;
  if (ct.brake_balance >= 0.0) mt.brake_balance_front = std::clamp(ct.brake_balance, 0.30, 0.75);
  if (ct.brake_pressure > 0.0) mt.brake_pressure_scale = std::clamp(ct.brake_pressure, 0.50, 2.00);
  if (ct.rear_diff_accel >= 0.0) mt.diff_accel_rear = std::clamp(ct.rear_diff_accel, 0.0, 1.0);
  if (ct.rear_diff_decel >= 0.0) mt.diff_decel_rear = std::clamp(ct.rear_diff_decel, 0.0, 1.0);
  if (ct.center_diff_split >= 0.0) mt.diff_center_split = std::clamp(ct.center_diff_split, 0.0, 1.0);
  return mt;
}

Fm3BenchmarkStats Fm3TuningStore::recalculate_benchmarks(const drive::CarParams& base_params,
                                                         const cars::CarPhysics& phys,
                                                         const drive::MotorsportTuning& tuning,
                                                         const garage::PiConfig& pi_cfg,
                                                         const std::vector<garage::ClassBand>& bands,
                                                         const Fm3CarPerfPredModel* mlp) {
  drive::CarParams tuned = base_params;
  drive::apply_tuning_to_car_params(tuning, tuned);
  return compute_fm3_benchmarks(tuned, phys, pi_cfg, bands, mlp);
}

std::string Fm3TuningStore::serialize_named_tune(const Fm3NamedTune& setup) {
  std::ostringstream os;
  os.imbue(std::locale::classic());
  os << "shift-fm3-tune 1\n";
  os << "name=" << setup.name << "\n";
  os << "car_id=" << setup.car_id << "\n";
  if (!setup.description.empty()) os << "description=" << setup.description << "\n";
  os << drive::serialize_tuning(setup.tuning);
  return os.str();
}

bool Fm3TuningStore::parse_named_tune(std::string_view text, Fm3NamedTune& out, std::string* err) {
  out = Fm3NamedTune{};
  std::istringstream is{std::string(text)};
  is.imbue(std::locale::classic());
  std::string line;
  std::ostringstream tuning_body;
  bool seen_header = false;
  while (std::getline(is, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.empty()) continue;
    if (!seen_header && line.rfind("shift-fm3-tune", 0) == 0) {
      seen_header = true;
      continue;
    }
    const auto eq = line.find('=');
    if (eq == std::string::npos) continue;
    const std::string key = line.substr(0, eq);
    const std::string val = line.substr(eq + 1);
    if (key == "name") {
      out.name = val;
    } else if (key == "car_id") {
      out.car_id = std::strtoll(val.c_str(), nullptr, 10);
    } else if (key == "description") {
      out.description = val;
    } else {
      tuning_body << line << "\n";
    }
  }
  if (!drive::parse_tuning(tuning_body.str(), out.tuning)) {
    if (err) *err = "failed to parse MotorsportTuning fields";
    return false;
  }
  if (out.name.empty()) out.name = "setup";
  return true;
}

bool Fm3TuningStore::save_setup(const std::filesystem::path& state_root, const Fm3NamedTune& setup,
                                std::string* err) const {
  const auto dir = tunes_directory(state_root);
  const auto path = dir / (sanitize_tune_name(setup.name) + ".tune");
  return drive::atomic_write_file(path, serialize_named_tune(setup), err);
}

bool Fm3TuningStore::load_setup(const std::filesystem::path& state_root, std::string_view name, Fm3NamedTune& out,
                                std::string* err) const {
  const auto path = tunes_directory(state_root) / (sanitize_tune_name(name) + ".tune");
  std::ifstream f(path, std::ios::binary);
  if (!f) {
    if (err) *err = "tune file not found: " + path.string();
    return false;
  }
  std::ostringstream ss;
  ss << f.rdbuf();
  return parse_named_tune(ss.str(), out, err);
}

std::vector<std::string> Fm3TuningStore::list_setups(const std::filesystem::path& state_root) const {
  std::vector<std::string> out;
  std::error_code ec;
  const auto dir = tunes_directory(state_root);
  if (!std::filesystem::is_directory(dir, ec)) return out;
  for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
    if (!entry.is_regular_file(ec)) continue;
    if (entry.path().extension() == ".tune") {
      out.push_back(entry.path().stem().string());
    }
  }
  std::sort(out.begin(), out.end());
  return out;
}

bool Fm3TuningStore::delete_setup(const std::filesystem::path& state_root, std::string_view name,
                                  std::string* err) const {
  std::error_code ec;
  const auto path = tunes_directory(state_root) / (sanitize_tune_name(name) + ".tune");
  if (!std::filesystem::remove(path, ec)) {
    if (err) *err = "failed to delete tune: " + path.string();
    return false;
  }
  return true;
}

}  // namespace shift::games::fm3
