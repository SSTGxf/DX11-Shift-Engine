---
title: Vehicle physics
section: Technical
order: 2
description: Deep technical documentation of Shift Engine's 360 Hz vehicle physics, two-load combined-slip tyres, coupled 4x4 LSD/AWD solver, BVH8 SIMD collision, voxel damage, AI planning, FFB and UDP telemetry.
---

# Vehicle physics, tyres, damage & AI

Shift Engine's vehicle simulation lives in `libs/drive` (`namespace drive`), a standalone, deterministic, double-precision C++20 physics library with zero graphics or OS dependencies. It models each car as a 6-DOF rigid body with four raycast suspension corners, two-load combined-slip tyres, a coupled implicit 4-wheel driveline/differential solver, 3D aerodynamics, body collision spheres, a 10×10×10 voxel deformation grid, and an empirical AI speed/steering planner.

## Coordinate frame & stepping rates

- **Body & world frame:** Right-handed Y-up: `+X` right, `+Y` up, `+Z` forward. (`.carbin` visual meshes store `-Z` forward; the renderer mirrors Z on upload so physics never sees the mirror.)
- **Wheel ordering:** `0 = LF`, `1 = RF`, `2 = LR`, `3 = RR`. Axle `0` is front, axle `1` is rear (`axle_of(w) = w < 2 ? 0 : 1`).
- **Fixed outer step + substeps:** `Vehicle::step()` advances by `kStep = 1/120 s` (120 Hz), decoupled from display refresh rate. Each outer step splits into `n = ceil(dt * CarPhysicsUpdateHz)` inner substeps (`substeps_for()`), yielding **3 substeps per outer step (~360 Hz)** at the default rate.
- **Per-car data wiring:** `from_physics.h` (`params_from_physics()`) populates `CarParams` directly from the disc's `gamedb.slt` tables, `physics.zip`, and `.carbin` wheel geometry. Leaving `CarParams` at its defaults constructs a clean synthetic test vehicle with zero game data.

### Substep execution order (`Vehicle::substep`)

Every 360 Hz substep executes six deterministic stages in `libs/drive/src/vehicle.cpp`:

1. **Suspension & ground contact** — Ackermann steering, multi-pass tyre raycasts, procedural surface bumpiness, soft-ground springiness, preloaded springs, bump/rebound dampers, progressive bumpstops, anti-roll bars, and airborne gravity scaling.
2. **Brakes, rev limiter, ABS & STM** — 40 ms rev-limiter cut, per-car brake curve & speed-dependent deceleration table, asymmetric Stability Management (STM), and steering-dependent ABS slip release.
3. **Combined-slip tyres & spin linearization** — Two-load blended longitudinal/lateral curves, normalized combined slip circle, off-road peak shift, rear-grip fix, and finite-difference longitudinal slope `dFx/domega` for implicit wheel integration.
4. **Coupled driveline, clutch, TCS & 4×4 LSD solve** — 2-stage TCS, 15 Hz turbo/supercharger boost filter, locked/slipping clutch solver, and a simultaneous 4×4 active-set implicit solve across front, rear, and center limited-slip differentials.
5. **Body forces, yaw-torque shaping & 3D aerodynamics** — Re-evaluated post-spin tyre forces, velocity-dependent surface drag (`VelDepFriction`), `FrictionTorqueMod` yaw-torque shaping, per-surface linear/angular mud/water drag, and 3D drag + pitch-sensitive front/rear downforce.
6. **Semi-implicit Euler integration, body contacts & rollover guard** — Linear and gyroscopic angular velocity update (`tau - omega x (I * omega)`), body collision sphere impulses + push-out, `GimbalLock` tilt spring, and quaternion pose integration.

---

## 1. Suspension, bumpstops & procedural surfaces

### Preloaded raycast geometry

Each wheel hardpoint sits `rest_length` (plus per-axle tuning `ride_height_delta`) above the wheel center at rest. On `Vehicle` construction, static corner preloads `preload_[i]` are computed from the center of mass between the axles and across each track so that at zero compression the springs hold the car exactly at its rest pose.

Each raycast probes downward along the body `-up` axis starting `probe_height` (1.0 m) above the hardpoint so a wheel driven into steeply rising ground still locates the surface. Up to 5 pass-through rejections filter out near-vertical walls (`dot(normal, up) < 0.17`) or curbs the top of the tyre sweep would penetrate by more than `0.30 m` (leaving those hits for the body collision spheres).

### Springs, dampers, bumpstops & anti-roll bars

For a grounded wheel with geometric compression `c` and compression rate `c_dot`:

- **Spring & damper force:** `travel = min(c, bump_travel[axle])`. Damper force uses asymmetric `bump_rate` (`c_dot > 0`) vs. `rebound_rate` (`c_dot < 0`), clamped to `[-rebound_damper_clamp, +damper_clamp]`.
- **Bumpstops:** Compression past `bump_travel[axle]` drives `bump_spring = min(bumpstop_rate * over, 2.5 * m * g)`. Bumpstop damping acts on the contact point's actual closing speed along the ground normal (`dot(v_contact, normal)`) rather than differentiated compression, preventing single-substep curb spikes while dissipating jump-landing energy without pogo bounce.
- **Anti-roll bars:** For each axle with both wheels grounded, `f_arb = antiroll_rate * (c_L - c_R) + antiroll_damping * (rate_L - rate_R)` transfers load equal-and-opposite between left and right corners.
- **Airborne gravity:** Off-ground tyres apply `per_tyre_off_gravity_scale` (default `1.05` per lifted wheel) or `airborne_gravity_scale` (`1.15` when all 4 wheels are airborne).

### Procedural surface bumpiness & soft-ground springiness

Each `SurfaceTyre` carries properties loaded from `SurfaceTypes.xml`:

- **9 procedural Bumpiness noise types (`eval_surface_bumpiness`):** Supports `HeightGrid` (1), `Simplex` (2), `Ridges` (3, squared `(1 - |n|)^2`), `RidgesAndBumps` (4), 4-octave `Simplex4` / `Simplex4Power` / `Simplex4Abs` (5–7), 3-octave multiplied `Simplex3Multiplied` (8), and analytical `SinWave` (9). Both height perturbation (low-pass filtered with `tau = 25 ms` to avoid 360 Hz damper spikes) and analytical normal gradients `(dh/dx, dh/dz)` are applied per wheel.
- **Soft-ground Springiness:** On deformable surfaces (dirt, gravel, grass, mud) above `spring_norm_y_cutoff` and `spring_speed_cutoff`, wheel compression yields via a slew-clamped deflection smoothed across a 3-sample moving-average ring buffer, decaying cleanly upon returning to tarmac.
- **Surface drag & steering caps:** Grounded wheels average `LinearDrag`, `AngularDrag`, `MaxSteeringLockCap`, `SteeringRateMult`, `AeroDragScale`, `ChaseCamSpringMultiplier`, and `SteerTorque` with an `80 ms` slew filter (held for `0.25 s` over airborne crests).

---

## 2. Two-load combined-slip tyre model

Tyre forces are evaluated from two load-dependent friction curves (`TyreCurves`: light load `~10.2 kgf` and heavy load `~1019.7 kgf`, clamped at `5000 kgf`) for both longitudinal and lateral axes (`List_TireFrictionMultiCurve`).

### Normalized combined slip

Given wheel contact velocity `(v_x, v_y)` in the tyre's ground-projected heading frame and floor speed `v_min = max(|v_x|, slip_speed_floor)`:

```text
sigma = (omega * r - v_x) / v_min                  // longitudinal slip ratio
alpha = atan2(v_y, v_min) * (180 / pi)             // slip angle in degrees

sig_pk    = longitudinal.peak_slip(load_kgf, sidewall_stretch)
alpha_pk  = clamp(lateral.peak_slip(load_kgf, sidewall_stretch), min_deg, max_deg)
alpha_nrm = lerp(alpha_pk, surf.off_road_peak_sa, surf.off_roadness)

sx = sigma / sig_pk
sy = alpha / alpha_nrm
s  = max(hypot(sx, sy), 1e-4)                      // combined normalized slip
```

Both axes are then sampled at the combined slip magnitude `s` and projected along `(sx / s, sy / s)`:

```text
mu_x = longitudinal.value(s * sig_pk,   load_kgf, stretch, long_curve_scale) * width_scale
mu_y = lateral.value     (s * alpha_pk, load_kgf, stretch, lat_curve_scale)  * width_scale

Fx =  mu_x * (sx / s) * N * kx
Fy = -mu_y * (sy / s) * N * ky
```

The scaling chains `kx` and `ky` compose surface grip, rear surface multiplier, handbrake grip multiplier (`HandbrakeGripMultiplier`), axle/compound/width/misc scales, vehicle damage tyre grip, and either braking friction (`brake_friction_scale`) on decelerating wheels or speed-blended acceleration friction (`accel_scale0 -> accel_scale1` over `accel_speed0..accel_speed1`). On rear wheels, `rear_fix_scale` smoothly fades out with normalized slip angle and front steering angle.

### Implicit wheel spin linearization

Explicitly integrating wheel spin `omega` at low speeds or high tyre stiffness causes numerical chatter. Before solving the driveline, Shift Engine computes the finite-difference longitudinal stiffness `slope[i] = max(0, dFx/domega)` and folds `dt * r * slope[i]` into each wheel's effective inertia:

```text
J_eff[i] = wheel_inertia + reflected_driveline_inertia * weight[i] + dt * r[i] * slope[i]
```

After updating `omega_new[i]`, tyre forces are re-evaluated at `omega_new[i]` so post-peak slip never overshoots. Velocity-dependent rolling/sliding drag (`VelDepFriction`) is added along local wheel axes with a slew-clamped coefficient (`max_vel_dep_coeff_vel`).

---

## 3. Engine, forced induction, clutch & coupled 4×4 LSD solver

### Engine, rev limiter & forced induction

- **Torque curve:** Sampled from `torque_curve` scaled by `torque_scale` (base + upgrades). Closed-throttle engine braking ramps linearly from `-1.0 * engine_braking` at idle/800 RPM to `-2.63 * engine_braking` at redline.
- **Rev limiter:** Arms above halfway between `redline_rpm` and `torque_curve_max_rpm`, cutting throttle to `0` for `40 ms` without opening the turbo blow-off valve (so boost doesn't falsely dump on limiter bounce).
- **Turbo & supercharger (`update_boost`):** Turbo spool tracks turbine power lag into a **15 Hz boost pressure filter** with high-RPM dropoff scaling; superchargers (DSC/CSC) scale linearly with RPM through the same 15 Hz filter.
- **GameTorqueScale:** Scales drive torque delivered to the wheels while preserving full reflected engine inertia `G^2 * J_e` and unscaled clutch capacity checks.

### Coupled 4×4 implicit driveline & LSD solve

Independent sequential passes over center, front, and rear limited-slip differentials can oscillate when an AWD car locks multiple diffs under hard acceleration or braking. Shift Engine solves all four wheel angular velocities **simultaneously** in a 4×4 linear system (`solve_4x4`) with an active-set loop (up to 4 iterations, coupled with up to 2 outer clutch passes):

- Each LSD (front, rear, center) computes its torque ceiling `t_max` by interpolating between `decel` and `accel` locking limits from signed total driveline torque `T_drive = tc_wheel_side * G`.
- Within `[-RelVelClamp, +RelVelClamp]` (converted from RPM to rad/s), each differential contributes a linear coupling stiffness `k = t_max / clamp` into the 4×4 wheel inertia matrix; beyond `RelVelClamp`, the active set switches that diff to a saturated constant torque `±t_max` on the right-hand side.
- AWD open torque weights account for front/rear rolling-radius differences (`R_rear / (s_r * R_front + (1 - s_r) * R_rear)`), and the center diff compares front vs. rear axle angular speeds scaled by `r_front / r_rear`.

---

## 4. Steering, brakes, assists & yaw-torque shaping

- **Speed-sensitive steering curve (`init_steer_curve`):** Precomputed once per car across 31 speed samples up to 150 mph via 6 fixed-point lateral load-transfer passes (`steer_grip_accel`), evaluated at runtime with a 4-point **Catmull-Rom cubic spline**. Separate USB racing wheels in `900-degree linear` mode bypass gamepad speed narrowing.
- **Ackermann front geometry:** Front wheels steer to a common turn center on the rear axle line (`atan(wheelbase / (centre_x - wheel_x))`).
- **Per-car brake calibration (`init_brakes`):** Runs 6 fixed-point longitudinal load-transfer iterations at 50, 80, and 200 mph plus a 10-sample Catmull-Rom deceleration table to derive optimal axle brake bias and pressure scaling.
- **ABS & No-ABS regulation:** Averages longitudinal slip ratio over a rolling ring buffer (`abs_smoothing`, up to 8 substeps). Release thresholds interpolate with steering input (`no_steer -> full_steer`); after release, brake pressure recovers smoothly (`tau ~ 40 ms` scaled by wheel inertia) for progressive trail braking.
- **2-stage Traction Control (TCS):** Stage 1 rate-limits engine torque cut (`15 ms` attack / `45 ms` recovery) based on speed, steering, drivetrain layout, and yaw angle (`YawMinAngleForTCS..YawMaxAngleForTCS`). Stage 2 trims excess launch wheel speed during `GearState::kLaunch`.
- **Stability Management (STM):** Above `StabilityManageSpeed`, applies asymmetric outside-wheel braking (`+amt` outside, `-0.5 * amt` inside) proportional to mean rear slip angle, capped near `-0.9` slip when ABS is off so it never locks the outside wheel solid mid-slide.
- **`FrictionTorqueMod`:** Rescales and clamps summed tyre yaw torque about the body up axis by steering assist mode (`Assisted`, `Normal`, `Simulation`), drivetrain row, continuous grounded off-road weight, vehicle mass, body slip-angle cosine, and speed (`8..15 m/s` blend).

---

## 5. Aerodynamics, collision BVH8 & rollover guard

### 3D aerodynamics

Computed in the car's body frame (`vl = rotate_inverse(rot_, vel_)`):
- Quadratic longitudinal drag with high-speed ramp (`high_speed_drag_s0 -> s1`), front/rear aero part drag, active slipstream **drafting multipliers**, surface `AeroDragScale`, and body damage drag.
- Front and rear axle lateral drag (damping yaw at high speed) and vertical drag.
- Front and rear downforce with pitch angle-of-attack falloff (`max(0, 1 - |atan2(vy, vz)| / aero_zero_df_rad)`), applied at each axle's longitudinal lever arm (`z_f`, `z_r`) so downforce naturally pitches the chassis.

### SIMD BVH4 / BVH8 ground queries (`MeshGround`)

Colorado's triangle collision mesh is stored in `drive::MeshGround` (`libs/drive/include/drive/mesh_ground.h`):
- **4-wide SoA `Bvh4Node` (128 bytes, 2 cache lines)** + `TriPacket4` (176 bytes) for portable SIMD traversal and compact `NativeCache` serialization (`serialize_bvh4` / `deserialize_bvh4` — reloading cached Colorado tiles without rebuilding BVHs).
- **8-wide SoA `Bvh8Node` (256 bytes, 4 cache lines)** + `TriPacket8` (352 bytes) accelerated by hand-written assembly kernels:
  - **`libs/drive/src/bvh8_avx2.asm`:** x86-64 AVX2 + FMA + BMI1 division-free Möller-Trumbore triangle intersection.
  - **`libs/drive/src/bvh8_neon.S`:** ARM64 NEON traversal & packet intersection for Apple Silicon and Android.

### Body spheres & `GimbalLock`

Chassis-to-world impacts test per-car collision spheres (`BodyCollision::spheres`) against `MeshGround::sphere_contacts`, resolving normal restitution impulses, speed-blended Coulomb friction (`10..40 mph`), positional push-out, and per-axis `world_torque_scale` (`pitch`, `yaw`, `roll`). Past `GimbalCosAngle0` (`0.87`) and `GimbalCosAngle1` (`0.82`), the `GimbalLock` tilt spring and angular-velocity reflection prevent unnatural barrel-roll feedback while keeping kerb/crest dynamics intact.

---

## 6. Vehicle damage & 10×10×10 voxel deformation grid

Implemented in `libs/drive/include/drive/damage.h` and `damage.cpp`:

- **Three difficulty levels (`EDamageDifficulty`):** `Cosmetic` (visual deformation/scratches/glass only), `Limited` (`0.5` mechanical severity scaling, capped wear), and `Simulation` (full mechanical wear, `+150 RPM` over-rev engine damage at `0.3/s`, sputter cuts above `30%` engine damage, and clutch wear).
- **7 car-local mechanical falloff boxes & 21 channels:** Impacts map through 7 axis-aligned 3D falloff zones (`BodyCenter`, `Front`, `Rear`, `WheelFL/FR/RR/RL`) and 11 `List_DamageModDef` rows (thresholds converted from MPH via `* 0.44704`) into **21 mechanical damage channels** (9 vehicle-wide: engine, gearbox, driveline, clutch, steering with locked pull sign, body drag, front/rear downforce, fuel; plus 4 wheels × 3: tyre wear, brakes, suspension) — all serialized into the rewind ring buffer.
- **10×10×10 trilinear voxel deformation grid (`VoxelDamageGrid`):** Lazily allocates `1,000` cells × `8` corner floats (**32,000 bytes**) covering the car's `.carbin` bounding box. Impacts accumulate via Schlick falloff (`schlick_falloff`) up to `0.95` and support an **exact algebraic rewind inverse** (`rewind_corner_damage`) so rewinding smoothly restores dented panels, detached parts, broken glass (`kGlassBreakThreshold = 0.005`), and headlight crush offsets.

---

## 7. AI drivers, speed planner & rubberbanding

`libs/drive/include/drive/ai_driver.h` drives both 8-car race packs and autopilot/demo captures using a data-oriented SoA design (`O(1)` per car per step):

- **Per-car `AiCapacity` tables (40 speed bins, `2.5 m/s` spacing):** Computed directly from each car's own `CarParams` via 6 fixed-point lateral and braking load-transfer passes — meaning every upgraded AI opponent respects its actual tyres, weight distribution, drivetrain, and brakes.
- **Empirical `AiYawGain` (20 bins of `5 m/s`):** Built by stepping each car's actual physics model on flat ground with small steer inputs to measure steady-state yaw rate per unit steer.
- **3D road-geometry speed planner:** Uses horizontal curvature, vertical crest/dip curvature (`slope_curvature = 0.75`), road bank angle, grade, and per-segment `surface_grip` to compute corner speeds, then carries braking distance backwards along the racing line using the friction-circle budget `full * sqrt(1 - min(v_lim^2 / v_c^2, 1))`.
- **Configurable AI Rubberbanding:** Controlled live in Pause → Settings → Difficulty (or CLI flags `--ai-mode stock|fair|hard`, `--no-rubberband`, `--rubberband-strength 0..150`, `--rubberband-catchup 0..150`, `--rubberband-slowdown 0..150`). Players can run completely clean `Fair` racing (`rubberband = off`) or independently scale catchup and slowdown from `0%` to `150%`.

---

## 8. Racing wheels, FFB & UDP Telemetry Out

- **Separate USB Devices & FFB (`drive/wheel_ffb.h`):** Supports multi-USB setups (wheel base + separate pedals + H-shifter `1–7+R` + analog handbrake), `270°–1080°` linear steering mode, per-axis deadzones/saturation/linearity curves, physics-driven DirectInput Force Feedback (inertia, friction, damper, speed-stiffening spring, self-aligning torque, engine/road rumble split), and `ffb-trace-<time>.csv` recording.
- **Forza UDP Telemetry Out (`drive/telemetry_udp.h`):** Streams little-endian packets to SimHub, external dashboards, or motion rigs (default `127.0.0.1:5300`) in either:
  - **FM7 "Data Out" Dash** (`311 bytes`), or
  - **FH4/FH5 Horizon** (`324 bytes`: 232 B Sled + 12 B Horizon gap + Dash).
  Includes automatic `0.5 s` paused/stopped simulation detection (`IsRaceOn = 0` so bass shakers stay silent in menus) and an optional `telemetry-probe.csv` logger.
- **Rewind & replays (`drive/rewind.h`, `drive/replay.h`):** Rolling ring-buffer snapshots capture rigid-body pose/velocity, wheel spin/compression, gearbox/boost/clutch state, all 21 damage channels, and voxel impact history for seamless rewind playback.
