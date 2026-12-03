#include "drive/driving_line.h"

#include <algorithm>
#include <cmath>

namespace drive {

namespace {

uint8_t lerp_u8(uint8_t a, uint8_t b, double t) {
  const double v = double(a) + (double(b) - double(a)) * t;
  return uint8_t(std::clamp(std::lround(v), 0l, 255l));
}

double smoothstep01(double edge0, double edge1, double x) {
  if (edge1 <= edge0) return x >= edge1 ? 1.0 : 0.0;
  const double u = std::clamp((x - edge0) / (edge1 - edge0), 0.0, 1.0);
  return u * u * (3.0 - 2.0 * u);
}

double sample_signed_curvature(const RacingLine& line, size_t seg, double d) {
  const size_t n = line.size();
  if (n < 3) return 0.0;
  if (line.curvature.size() == n && seg + 1 < n) {
    const double span = line.dist[seg + 1] - line.dist[seg];
    const double u = span > 1e-6 ? std::clamp((d - line.dist[seg]) / span, 0.0, 1.0) : 0.0;
    return double(line.curvature[seg]) + (double(line.curvature[seg + 1]) - double(line.curvature[seg])) * u;
  }
  if (line.radius.size() == n && seg + 1 < n) {
    const double span = line.dist[seg + 1] - line.dist[seg];
    const double u = span > 1e-6 ? std::clamp((d - line.dist[seg]) / span, 0.0, 1.0) : 0.0;
    const double r0 = std::max(1.0, double(line.radius[seg]));
    const double r1 = std::max(1.0, double(line.radius[seg + 1]));
    const double k0 = 1.0 / r0, k1 = 1.0 / r1;
    return k0 + (k1 - k0) * u;
  }
  // Fallback: 3-point Menger curvature across +-7 m chord.
  double x0 = 0, y0 = 0, z0 = 0, h0 = 0;
  double xm = 0, ym = 0, zm = 0, hm = 0;
  double x1 = 0, y1 = 0, z1 = 0, h1 = 0;
  const double chord = 7.0;
  const double len = line.length();
  const double da = std::max(0.0, d - chord);
  const double db = std::min(len, d + chord);
  if (db - da < 1.0) return 0.0;
  line.pose(da, 0.0, x0, y0, z0, h0);
  line.pose(d, 0.0, xm, ym, zm, hm);
  line.pose(db, 0.0, x1, y1, z1, h1);
  const double ax = x0 - xm, az = z0 - zm;
  const double bx = x1 - xm, bz = z1 - zm;
  const double la = std::hypot(ax, az);
  const double lb = std::hypot(bx, bz);
  const double lc = std::hypot(bx - ax, bz - az);
  if (la * lb * lc <= 1e-9) return 0.0;
  return 2.0 * (ax * bz - az * bx) / (la * lb * lc);
}

double sample_line_field(const std::vector<float>& field, const RacingLine& line, size_t seg, double d,
                         double fallback = 0.0) {
  const size_t n = line.size();
  if (field.size() != n || n < 2 || seg + 1 >= n) return fallback;
  const double span = line.dist[seg + 1] - line.dist[seg];
  const double u = span > 1e-6 ? std::clamp((d - line.dist[seg]) / span, 0.0, 1.0) : 0.0;
  return double(field[seg]) + (double(field[seg + 1]) - double(field[seg])) * u;
}

double corner_speed_3d(const BrakingTable& table, double safety, double grip_scale, double kappa_signed,
                       double kappa_v, double bank_left, double max_speed, double slope_curvature) {
  constexpr double kG = DrivingLineOptions::kGravity;
  const double k = std::fabs(kappa_signed);
  if (k < 1e-6 && std::fabs(kappa_v) < 1e-6) return max_speed;
  const double theta = kappa_signed > 0.0 ? bank_left : -bank_left;
  const double s = std::sin(theta);
  const double co = std::cos(theta);
  double v = max_speed;
  for (int it = 0; it < 8; ++it) {
    const double a_lat = std::max(1.0, table.lateral_at(v) * grip_scale);
    const double mu = (safety * safety) * (a_lat / kG);
    const double num = kG * (s + mu * co);
    const double den = k * (co - mu * s) - slope_curvature * kappa_v * (s + mu * co);
    const double v2 = (den > 1e-6 && num > 0.0) ? (num / den) : (max_speed * max_speed);
    const double next = std::min(max_speed, std::sqrt(std::max(0.0, v2)));
    if (std::fabs(next - v) < 0.05) {
      v = next;
      break;
    }
    v = next;
  }
  return std::clamp(v, 3.0, max_speed);
}

}  // namespace

DrivingLineColor driving_line_color(double v_target, double v_car, DrivingLineMode mode) {
  if (mode == DrivingLineMode::kOff) return {0, 0, 0, 0};

  const double dv = v_target - v_car;
  const double t = std::clamp(std::fabs(dv) * 0.2, 0.0, 1.0);  // +-5.0 m/s linear band

  if (dv <= 0.0) {
    // Too fast / braking: Yellow -> Red, full opacity.
    return {
        lerp_u8(kDrivingLineYellow.r, kDrivingLineRed.r, t),
        lerp_u8(kDrivingLineYellow.g, kDrivingLineRed.g, t),
        lerp_u8(kDrivingLineYellow.b, kDrivingLineRed.b, t),
        255,
    };
  }

  // Safe / accelerating (dv > 0).
  if (mode == DrivingLineMode::kFull) {
    return {
        lerp_u8(kDrivingLineYellow.r, kDrivingLineGreen.r, t),
        lerp_u8(kDrivingLineYellow.g, kDrivingLineGreen.g, t),
        lerp_u8(kDrivingLineYellow.b, kDrivingLineGreen.b, t),
        255,
    };
  }

  // Braking Only: fade out accelerating segments via smooth alpha attenuation while
  // keeping Yellow/Red braking zones visible.
  return {
      kDrivingLineYellow.r,
      kDrivingLineYellow.g,
      kDrivingLineYellow.b,
      uint8_t(std::clamp(std::lround(255.0 * (1.0 - t)), 0l, 255l)),
  };
}

double DrivingLineSmoother::update(double raw_speed_mps, double dt_s) {
  const double raw = std::max(0.0, raw_speed_mps);
  if (!initialized || std::fabs(raw - speed_mps) > snap_delta_mps || dt_s > 0.5) {
    speed_mps = raw;
    initialized = true;
    return speed_mps;
  }
  if (dt_s <= 0.0) return speed_mps;
  const double tau = (raw >= speed_mps) ? std::max(1e-3, tau_up_s) : std::max(1e-3, tau_down_s);
  const double alpha = 1.0 - std::exp(-dt_s / tau);
  speed_mps += (raw - speed_mps) * alpha;
  return speed_mps;
}

BrakingTable BrakingTable::build(const CarParams& p) {
  BrakingTable tbl;
  constexpr double kG = DrivingLineOptions::kGravity;
  const double m = std::max(100.0, p.mass);
  const double weight = m * kG;

  // Speed-dependent lateral capability from ai_capacity (6-pass lateral load
  // transfer, cos(alpha_peak), yaw-balance cap, and aero downforce/lift).
  const AiCapacity cap = ai_capacity(p);
  for (int i = 0; i < kPoints; ++i) {
    const double v = i * kSpeedStepMps;
    const int idx = AiCapacity::index(v);
    tbl.lateral_mps2[size_t(i)] = std::max(2.5, double(cap.lateral[size_t(idx)]));
  }
  tbl.lateral_mu = std::max(0.3, tbl.lateral_mps2[2] / kG);

  const auto& wc = p.wheel_centres;
  const double zf = 0.5 * (wc[0].z + wc[1].z);
  const double zr = 0.5 * (wc[2].z + wc[3].z);
  const double wb = std::max(0.5, std::fabs(zf - zr));
  const double front_share =
      std::fabs(zf - zr) > 0.1 ? std::clamp((p.centre_of_mass.z - zr) / (zf - zr), 0.05, 0.95) : 0.5;
  const double h = std::max(0.0, p.centre_of_mass.y);
  const double axle_w[2] = {weight * front_share, weight * (1.0 - front_share)};

  const double rf = std::max(0.15, 0.5 * (p.tyre_radius[0] + p.tyre_radius[1]));
  const double rr = std::max(0.15, 0.5 * (p.tyre_radius[2] + p.tyre_radius[3]));
  // Maximum mechanical brake force per axle (2 wheels per axle; 0.81 full-press pedal curve).
  const double max_brake_f = 2.0 * p.front_brake_torque * 0.81 / rf;
  const double max_brake_r = 2.0 * p.rear_brake_torque * 0.81 / rr;

  // 10-point speed-vs-deceleration table (0, 10, ..., 90 m/s) scaled by
  // kBrakeSafetyMargin (accounts for ABS cycling, brake ramp, and pedal transition)
  // plus speed-dependent aerodynamic drag.
  if (p.use_per_car_brakes) {
    Vehicle probe(p);
    const double a_max = std::max(1.0, probe.brake_max_decel());
    for (int i = 0; i < kPoints; ++i) {
      const double v = i * kSpeedStepMps;
      const double aero_drag = (p.drag_quadratic * v * v + (v > 0.1 ? p.drag_constant : 0.0)) / m;
      tbl.decel_mps2[size_t(i)] = std::max(1.0, a_max * probe.decel_table_at(v) * kBrakeSafetyMargin + aero_drag);
    }
    return tbl;
  }
  for (int i = 0; i < kPoints; ++i) {
    const double v = i * kSpeedStepMps;
    const double aero_k = (v <= 15.0) ? 1.0 : (v >= 75.1 ? 0.78 : (1.0 - 0.22 * std::pow((v - 15.0) / 60.1, 3.8)));
    const double raw_df_f = (p.aero_df_front + p.aero_part_df_front) * v * v;
    const double raw_df_r = (p.aero_df_rear + p.aero_part_df_rear) * v * v;
    const double df_f = raw_df_f > 0.0 ? raw_df_f * aero_k : raw_df_f;
    const double df_r = raw_df_r > 0.0 ? raw_df_r * aero_k : raw_df_r;
    const double aw_f = std::max(0.0, axle_w[0] + df_f);
    const double aw_r = std::max(0.0, axle_w[1] + df_r);
    double a = 0.0;
    for (int pass = 0; pass < 6; ++pass) {
      const double transfer = std::min(m * a * h / wb, aw_r);
      const double lf = std::max(0.0, aw_f + transfer);
      const double lr = std::max(0.0, aw_r - transfer);
      const double tyre_f = lf * tyre_peak_mu(p, 0, TyrePeak::kBraking, 0.5 * lf, v);
      const double tyre_r = lr * tyre_peak_mu(p, 1, TyrePeak::kBraking, 0.5 * lr, v);
      const double bf = max_brake_f > 0.0 ? std::min(tyre_f, max_brake_f) : tyre_f;
      const double br = max_brake_r > 0.0 ? std::min(tyre_r, max_brake_r) : tyre_r;
      a = (bf + br) / m;
    }
    const double aero_drag = (p.drag_quadratic * v * v + (v > 0.1 ? p.drag_constant : 0.0)) / m;
    tbl.decel_mps2[size_t(i)] = std::max(1.0, a * kBrakeSafetyMargin + aero_drag);
  }
  return tbl;
}

namespace {

double eval_catmull_rom_table(const std::array<double, BrakingTable::kPoints>& arr, double speed_mps) {
  if (speed_mps <= 0.0) return arr[0];
  const double max_v = (BrakingTable::kPoints - 1) * BrakingTable::kSpeedStepMps;
  if (speed_mps >= max_v) return arr[BrakingTable::kPoints - 1];
  const double f = speed_mps / BrakingTable::kSpeedStepMps;
  const int i1 = std::clamp(int(std::floor(f)), 0, BrakingTable::kPoints - 2);
  const int i0 = std::max(0, i1 - 1);
  const int i2 = i1 + 1;
  const int i3 = std::min(BrakingTable::kPoints - 1, i1 + 2);
  const double u = f - double(i1);
  const double u2 = u * u;
  const double u3 = u2 * u;
  const double p0 = arr[size_t(i0)];
  const double p1 = arr[size_t(i1)];
  const double p2 = arr[size_t(i2)];
  const double p3 = arr[size_t(i3)];
  const double v = 0.5 * ((2.0 * p1) + (-p0 + p2) * u + (2.0 * p0 - 5.0 * p1 + 4.0 * p2 - p3) * u2 +
                          (-p0 + 3.0 * p1 - 3.0 * p2 + p3) * u3);
  const double lo = std::min(p1, p2);
  const double hi = std::max(p1, p2);
  const double pad = 0.1 * (hi - lo);
  return std::clamp(v, std::max(0.5, lo - pad), hi + pad);
}

}  // namespace

double BrakingTable::decel_at(double speed_mps) const {
  return eval_catmull_rom_table(decel_mps2, speed_mps);
}

double BrakingTable::lateral_at(double speed_mps) const {
  if (lateral_mps2[0] <= 0.0) return std::max(1.0, lateral_mu * DrivingLineOptions::kGravity);
  return eval_catmull_rom_table(lateral_mps2, speed_mps);
}

void build_driving_line(const RacingLine& line, const BrakingTable& table, double car_dist,
                        double car_speed, DrivingLineMode mode,
                        std::vector<DrivingLineSample>& out,
                        const DrivingLineOptions& opt) {
  out.clear();
  if (mode == DrivingLineMode::kOff || line.size() < 2) return;

  const double len = line.length();
  if (len <= 1e-3) return;

  const double step = std::max(0.5, opt.sample_step_m);
  const double behind = std::max(0.0, opt.behind_m);
  const bool wrap_loop = (opt.loop_length_m > 10.0 && opt.loop_length_m <= len + 1e-3);
  const double start_d = wrap_loop ? (car_dist - behind) : std::clamp(car_dist - behind, 0.0, len);
  const double visible_end_d = wrap_loop ? (car_dist + opt.ahead_m) : std::clamp(car_dist + opt.ahead_m, start_d, len);
  const double total_end_d =
      wrap_loop ? (visible_end_d + opt.brake_lookahead_m) : std::clamp(visible_end_d + opt.brake_lookahead_m, visible_end_d, len);
  if (visible_end_d - start_d < 0.5) return;

  const double pad_behind_m = std::max(4.0, 2.5 * std::max(0.0, opt.color_smooth_sigma_m));
  const double pad_steps = std::ceil((wrap_loop ? pad_behind_m : std::min(start_d, pad_behind_m)) / step);
  const double work_start_d = wrap_loop ? (start_d - pad_steps * step) : std::max(0.0, start_d - pad_steps * step);

  const double safety = std::clamp(opt.safety_factor, 0.5, 1.25);
  const double brk_dmg = std::clamp(opt.brake_damage_scale, 0.35, 1.0);
  const double grip_dmg = std::clamp(opt.grip_damage_scale, 0.35, 1.0);
  const bool has_planned_curv = (line.curvature.size() == line.size());

  auto map_d = [&](double d) -> double {
    if (!wrap_loop) return std::clamp(d, 0.0, len);
    double w = std::fmod(d, opt.loop_length_m);
    if (w < 0.0) w += opt.loop_length_m;
    return std::clamp(w, 0.0, len);
  };

  std::vector<DrivingLineSample> work;
  std::vector<double> kappa_raw;
  std::vector<double> kappa_v;
  std::vector<double> bank_left;
  std::vector<double> grade;
  std::vector<double> grip;
  const size_t approx = size_t((total_end_d - work_start_d) / step) + 2;
  work.reserve(approx);
  kappa_raw.reserve(approx);
  kappa_v.reserve(approx);
  bank_left.reserve(approx);
  grade.reserve(approx);
  grip.reserve(approx);

  size_t seg_hint = line.segment(map_d(work_start_d), 0);
  for (double d = work_start_d; d <= total_end_d + 1e-6; d += step) {
    const double clamped_d = std::min(d, total_end_d);
    const double qd = map_d(clamped_d);
    if (wrap_loop && qd < line.dist[seg_hint]) seg_hint = 0;
    seg_hint = line.segment(qd, seg_hint);

    double px = 0, py = 0, pz = 0, heading = 0;
    line.pose(qd, 0.0, px, py, pz, heading);

    // Heading 0 faces +z, positive toward +x -> forward = (sin h, cos h), right = (cos h, -sin h).
    const double rx = std::cos(heading);
    const double rz = -std::sin(heading);

    DrivingLineSample s;
    s.x = float(px);
    s.y = float(py);
    s.z = float(pz);
    s.right_x = float(rx);
    s.right_z = float(rz);
    s.dist = float(clamped_d);
    work.push_back(s);
    kappa_raw.push_back(sample_signed_curvature(line, seg_hint, qd));
    kappa_v.push_back(sample_line_field(line.curvature_v, line, seg_hint, qd, 0.0));
    bank_left.push_back(sample_line_field(line.bank_left, line, seg_hint, qd, 0.0));
    grade.push_back(sample_line_field(line.grade, line, seg_hint, qd, 0.0));
    grip.push_back(double(line.grip_at(seg_hint)));
    if (clamped_d >= total_end_d - 1e-6) break;
  }

  if (work.size() < 2) return;

  // 1. Compute 3D corner speed using speed-dependent lateral grip (with aero
  //    downforce & load transfer), road banking, vertical crest/dip curvature,
  //    and per-sample surface grip. Only apply curvature smoothing when the
  //    input line lacked plan_geometry() curvature (raw polylines).
  constexpr double kKappaSigmaM = 2.0;
  constexpr double kKappaInv2Sig2 = 0.5 / (kKappaSigmaM * kKappaSigmaM);
  constexpr double kKappaMaxRadM = 2.5 * kKappaSigmaM;
  for (size_t i = 0; i < work.size(); ++i) {
    double kappa = kappa_raw[i];
    if (!has_planned_curv) {
      const double di = double(work[i].dist);
      double num = kappa_raw[i];
      double den = 1.0;
      for (size_t j = i; j-- > 0;) {
        const double dd = di - double(work[j].dist);
        if (dd > kKappaMaxRadM) break;
        const double w = std::exp(-dd * dd * kKappaInv2Sig2);
        num += w * kappa_raw[j];
        den += w;
      }
      for (size_t j = i + 1; j < work.size(); ++j) {
        const double dd = double(work[j].dist) - di;
        if (dd > kKappaMaxRadM) break;
        const double w = std::exp(-dd * dd * kKappaInv2Sig2);
        num += w * kappa_raw[j];
        den += w;
      }
      kappa = den > 1e-9 ? (num / den) : kappa_raw[i];
    }
    const double v_corner = corner_speed_3d(table, safety, grip[i] * grip_dmg, kappa, kappa_v[i], bank_left[i],
                                            opt.max_speed_mps, opt.slope_curvature);
    work[i].v_corner = float(v_corner);
    work[i].v_target = float(v_corner);
  }

  // 2. Backward braking integration along the spline at fixed step 1/75 s
  //    with friction-circle coupling (sqrt(1 - v^2 / v_corner^2)) and road
  //    grade (uphill aids braking, downhill lengthens braking zones).
  constexpr double dt = DrivingLineOptions::kBrakeStepS;
  constexpr double kG = DrivingLineOptions::kGravity;
  for (size_t i = work.size() - 1; i-- > 0;) {
    const double ds = double(work[i + 1].dist) - double(work[i].dist);
    if (ds <= 1e-6) {
      work[i].v_target = std::min(work[i].v_target, work[i + 1].v_target);
      continue;
    }
    const double grip_i = grip[i];
    const double vc_i = std::max(1.0, double(work[i].v_corner));
    const double grade_i = grade[i];
    double v = double(work[i + 1].v_target);
    double rem = ds;
    while (rem > 1e-6 && v < vc_i - 1e-4 && v < opt.max_speed_mps) {
      const double fc_ratio = std::min(0.96, (v * v) / (vc_i * vc_i));
      const double fc = std::sqrt(std::max(0.04, 1.0 - fc_ratio));
      const double a_brk = table.decel_at(v) * brk_dmg * grip_i * fc;
      // Uphill (grade > 0) adds gravity deceleration; downhill (grade < 0) reduces it.
      const double a = std::max(0.8, a_brk + kG * grade_i);
      const double step_ds = v * dt + 0.5 * a * dt * dt;
      if (step_ds >= rem) {
        v = std::sqrt(v * v + 2.0 * a * rem);
        rem = 0.0;
      } else {
        v += a * dt;
        rem -= step_ds;
      }
      if (v > opt.max_speed_mps) v = opt.max_speed_mps;
    }
    work[i].v_target = float(std::min(vc_i, v));
  }

  // 3. Forward corner-exit acceleration envelope: prevents an instantaneous 1-sample
  //    Red -> Green cliff right past an apex by unwinding target speed physically.
  if (opt.exit_accel_mps2 > 0.0) {
    const double a_exit_base = std::max(1.0, opt.exit_accel_mps2);
    for (size_t i = 1; i < work.size(); ++i) {
      const double ds = double(work[i].dist) - double(work[i - 1].dist);
      if (ds <= 1e-6) continue;
      const double a_exit = std::max(1.0, a_exit_base * grip[i]);
      const double v_prev = double(work[i - 1].v_target);
      const double v_up = std::min(opt.max_speed_mps, std::sqrt(v_prev * v_prev + 2.0 * a_exit * ds));
      if (v_up < double(work[i].v_target)) {
        work[i].v_target = float(v_up);
      }
    }
  }

  // 4. Spatial Gaussian filter on display target speed so braking-zone colour transitions
  //    glide continuously across entry, apex, and exit without abrupt per-sample jumps,
  //    while preserving exact physics `v_target` for auto-brake consumers.
  std::vector<double> v_display(work.size());
  if (opt.color_smooth_sigma_m > 0.1) {
    const double sigma = opt.color_smooth_sigma_m;
    const double inv_2sig2 = 0.5 / (sigma * sigma);
    const double max_rad = 2.5 * sigma;
    for (size_t i = 0; i < work.size(); ++i) {
      const double di = double(work[i].dist);
      double num = double(work[i].v_target);
      double den = 1.0;
      for (size_t j = i; j-- > 0;) {
        const double dd = di - double(work[j].dist);
        if (dd > max_rad) break;
        const double w = std::exp(-dd * dd * inv_2sig2);
        num += w * double(work[j].v_target);
        den += w;
      }
      for (size_t j = i + 1; j < work.size(); ++j) {
        const double dd = double(work[j].dist) - di;
        if (dd > max_rad) break;
        const double w = std::exp(-dd * dd * inv_2sig2);
        num += w * double(work[j].v_target);
        den += w;
      }
      v_display[i] = den > 1e-9 ? (num / den) : double(work[i].v_target);
    }
  } else {
    for (size_t i = 0; i < work.size(); ++i) v_display[i] = double(work[i].v_target);
  }

  // 5. Emit only the visible window [start_d, visible_end_d] with smooth colours and
  //    smoothstep near-car bumper clearance fade-in and far-horizon distance fade-out.
  out.reserve(work.size());
  double tail_d = visible_end_d;
  for (size_t i = work.size(); i-- > 0;) {
    const double di = double(work[i].dist);
    if (di <= visible_end_d + 1e-3) {
      tail_d = di;
      break;
    }
  }
  for (size_t i = 0; i < work.size(); ++i) {
    auto s = work[i];
    if (double(s.dist) < start_d - 1e-3) continue;
    if (double(s.dist) > visible_end_d + 1e-3) break;
    s.color = driving_line_color(v_display[i], car_speed, mode);
    if (opt.fade_ends) {
      double end_alpha = 1.0;
      if (behind <= 1e-6 && opt.near_fade_end_m > opt.near_fade_start_m) {
        const double ahead = double(s.dist) - car_dist;
        end_alpha = std::min(end_alpha, smoothstep01(opt.near_fade_start_m, opt.near_fade_end_m, ahead));
      } else {
        const double from_start = double(s.dist) - start_d;
        end_alpha = std::min(end_alpha, smoothstep01(0.0, 4.0, from_start));
      }
      if (opt.far_fade_m > 1e-3) {
        const double to_end = tail_d - double(s.dist);
        end_alpha = std::min(end_alpha, smoothstep01(0.0, opt.far_fade_m, to_end));
      }
      s.color.a = uint8_t(std::clamp(std::lround(double(s.color.a) * end_alpha), 0l, 255l));
    }
    out.push_back(s);
  }
}

void build_driving_line_mesh(const std::vector<DrivingLineSample>& samples, double half_width_m,
                             double lift_m, std::vector<DrivingLineVertex>& out_triangles) {
  out_triangles.clear();
  if (samples.size() < 2) return;
  const float hw = float(std::max(0.05, half_width_m));
  const float lift = float(lift_m);

  // Precompute left/right ribbon edges and guard inner-edge vertices against backward folding
  // on tight corners where the ribbon half-width exceeds the inner turn radius.
  struct EdgePair {
    float lx, lz;
    float rx, rz;
  };
  std::vector<EdgePair> edges(samples.size());
  for (size_t i = 0; i < samples.size(); ++i) {
    const auto& s = samples[i];
    edges[i] = {s.x - s.right_x * hw, s.z - s.right_z * hw, s.x + s.right_x * hw, s.z + s.right_z * hw};
    if (i > 0) {
      const float fx = s.x - samples[i - 1].x;
      const float fz = s.z - samples[i - 1].z;
      if (fx * fx + fz * fz > 1e-6f) {
        if ((edges[i].lx - edges[i - 1].lx) * fx + (edges[i].lz - edges[i - 1].lz) * fz < 0.0f) {
          edges[i].lx = edges[i - 1].lx;
          edges[i].lz = edges[i - 1].lz;
        }
        if ((edges[i].rx - edges[i - 1].rx) * fx + (edges[i].rz - edges[i - 1].rz) * fz < 0.0f) {
          edges[i].rx = edges[i - 1].rx;
          edges[i].rz = edges[i - 1].rz;
        }
      }
    }
  }

  out_triangles.reserve((samples.size() - 1) * 6);
  for (size_t i = 0; i + 1 < samples.size(); ++i) {
    const auto& a = samples[i];
    const auto& b = samples[i + 1];
    if (a.color.a == 0 && b.color.a == 0) continue;

    const float a_dt = std::clamp(a.tilt_dy, -0.35f, 0.35f) * hw;
    const float b_dt = std::clamp(b.tilt_dy, -0.35f, 0.35f) * hw;
    const DrivingLineVertex al{edges[i].lx, a.y + lift - a_dt, edges[i].lz, -1.0f, a.dist, a.color.r, a.color.g, a.color.b, a.color.a};
    const DrivingLineVertex ar{edges[i].rx, a.y + lift + a_dt, edges[i].rz, 1.0f, a.dist, a.color.r, a.color.g, a.color.b, a.color.a};
    const DrivingLineVertex bl{edges[i + 1].lx, b.y + lift - b_dt, edges[i + 1].lz, -1.0f, b.dist, b.color.r, b.color.g, b.color.b, b.color.a};
    const DrivingLineVertex br{edges[i + 1].rx, b.y + lift + b_dt, edges[i + 1].rz, 1.0f, b.dist, b.color.r, b.color.g, b.color.b, b.color.a};

    out_triangles.push_back(al);
    out_triangles.push_back(ar);
    out_triangles.push_back(br);

    out_triangles.push_back(al);
    out_triangles.push_back(br);
    out_triangles.push_back(bl);
  }
}

bool auto_brake_target(const RacingLine& line, const BrakingTable& table, double car_dist, double car_speed,
                       double& v_target) {
  std::vector<DrivingLineSample> samples;
  build_driving_line(line, table, car_dist, std::max(0.0, car_speed), DrivingLineMode::kBrakingOnly, samples);
  if (samples.empty()) return false;
  v_target = samples.back().v_target;
  for (const auto& s : samples) {
    if (s.dist >= car_dist) {
      v_target = s.v_target;
      break;
    }
  }
  return true;
}

bool auto_brake_target_on_path(std::span<const float> x, std::span<const float> z, const BrakingTable& table,
                               double car_speed, double& v_target) {
  if (x.size() < 2 || x.size() != z.size()) return false;
  const RacingLine line = RacingLine::from_points(x, z);
  return auto_brake_target(line, table, 0.0, car_speed, v_target);
}

}  // namespace drive
