---
title: Vehicle physics
section: Technical
order: 2
description: Visual and technical guide to Shift Engine's 360 Hz vehicle physics, two-load combined-slip tyres, coupled 4x4 LSD/AWD solver, BVH8 SIMD collision, voxel damage, AI planning, FFB and UDP telemetry.
---

# Vehicle physics, tyres, damage & AI

Shift Engine's vehicle model lives in `libs/drive` (`namespace drive`) — a standalone, deterministic, double-precision C++20 library with zero graphics or OS dependencies. Every car runs as a 6-DOF rigid body in a right-handed Y-up frame (`+X` right, `+Y` up, `+Z` forward; wheels `0=LF, 1=RF, 2=LR, 3=RR`) stepped at a fixed **120 Hz** outer rate split into **3 × 360 Hz** internal substeps.

{{diagram:physics-loop|The 6-stage 360 Hz substep loop inside libs/drive/src/vehicle.cpp. Every car's parameters come from gamedb.slt + physics.zip via from_physics.h (or synthetic defaults in unit tests).}}

## Tyres, coupled 4×4 driveline & damage

{{diagram:physics-tyre-driveline|Left: two-load blended combined-slip friction curves and normalized slip circle with linearized implicit wheel spin inertia. Right: simultaneous 4×4 active-set LSD/AWD solver and 10×10×10 voxel damage grid.}}

## Subsystem breakdown

<div class="cards">
  <div class="card">
    <p class="card-title">Suspension &amp; multi-title surfaces</p>
    <p>Preloaded raycast corners with 5-pass wall/curb filtering, asymmetric bump/rebound dampers, closing-speed bumpstops, anti-roll bars, FH1 procedural <code>SurfaceTypes.xml</code> Bumpiness/Springiness, FM3 retail <code>Media/Physics/surfaceTypes.xml</code> (53 surfaces incl. rumble curbs &amp; gravel traps), and FH2 cross-country off-road surface profiles.</p>
  </div>
  <div class="card">
    <p class="card-title">Two-load combined-slip tyres</p>
    <p>Blends light (~10.2 kgf) and heavy (~1019.7 kgf) friction curves by corner load, evaluates normalized combined slip <code>s = hypot(sx, sy)</code> with off-road peak slip shift, and folds <code>dFx/dω</code> into implicit wheel inertia <code>J_eff</code>.</p>
  </div>
  <div class="card">
    <p class="card-title">Coupled 4×4 implicit LSD &amp; boost</p>
    <p>Solves all 4 wheel speeds simultaneously in <code>solve_4x4()</code> with active-set lockup across front, rear, and radius-matched AWD center LSDs — eliminating multi-diff oscillation — alongside a 15 Hz turbo/SC boost filter and 40 ms rev cut.</p>
  </div>
  <div class="card">
    <p class="card-title">Brakes, ABS, TCS, STM &amp; yaw shaping</p>
    <p>6-pass per-car brake calibration, steering-dependent ABS with 40 ms recovery, 2-stage TCS, asymmetric outside-wheel STM, Catmull-Rom speed-sensitive steering, and <code>FrictionTorqueMod</code> yaw-torque shaping.</p>
  </div>
  <div class="card">
    <p class="card-title">SIMD BVH8 collision &amp; 3D aero</p>
    <p><code>MeshGround</code> packs 4-wide BVH4 (128 B) and 8-wide BVH8 (256 B) SoA trees with hand-written AVX2+FMA+BMI1 (<code>bvh8_avx2.asm</code>) and ARM64 NEON (<code>bvh8_neon.S</code>) kernels, body spheres + <code>GimbalLock</code>, and pitch-AoA 3D downforce/drafting.</p>
  </div>
  <div class="card">
    <p class="card-title">10×10×10 voxel damage &amp; rewind</p>
    <p>Lazily allocated 32 KB trilinear voxel deformation grid with Schlick falloff and an <strong>exact algebraic rewind inverse</strong>, plus 7 car-local falloff boxes driving 21 rewind-serialized mechanical damage channels.</p>
  </div>
</div>

## AI drivers, motorsport simulation, wheels & UDP telemetry

| Module | Header | Key capabilities |
| --- | --- | --- |
| **Motorsport consumables & pits** | `drive/motorsport_sim.h`, `drive/surface_types.h` | Pluggable `HandlingPolicyKind` (`kForzaHorizon`, `kMotorsport360Hz`, `kMotorsportPirelli`, `kArcadeSimcade`); 3-zone Inner/Mid/Outer tyre thermal model, dynamic PSI, progressive wear, fuel burn, brake rotor heat/glow; `PitStopController` (60 km/h pit limiter, `.pit` spline autopilot, timed tyre/fuel/repair service); FM3 `surfaceTypes.xml` (53 surfaces) and FH2 off-road profiles. |
| **AI speed & multi-class planner** | `drive/ai_driver.h`, `race/race_director.h` | Data-oriented SoA `O(1)` updates; 40-bin `AiCapacity` tables & 20-bin `AiYawGain`; `IRacingLineProvider` (`OWTM` `.owt` and `MLPDataStart` `.geo`/`.irt`/`.seg`/`.pit`); multi-class LMP1/GT2 pace scaling, blue-flag off-line yielding and overtaking lane selection; live **AI Rubberbanding** toggle & strength/catchup/slowdown (`0%–150%`). |
| **Separate USB wheels & FFB** | `drive/wheel_ffb.h` | Multi-USB wheel base + separate pedals + H-shifter (`1–7+R`) + analog handbrake, `270°–1080°` linear mode, physics-driven DirectInput FFB (inertia, friction, damper, aligning torque, road/engine rumble split), and `ffb-trace.csv` recorder. |
| **Forza UDP Telemetry Out** | `drive/telemetry_udp.h` | Streams **FM7 Data Out Dash** (`311 B`) or **FH4/5 Horizon** (`324 B`) little-endian UDP packets (default `127.0.0.1:5300`) for SimHub & motion rigs, with `0.5 s` pause auto-muting (`IsRaceOn = 0`). |
| **Rewind & replays** | `drive/rewind.h`, `drive/replay.h` | Rolling ring-buffer snapshots (`15 s @ 20 Hz` multi-car rewind in FH2/FM3) preserving pose, wheel spin/compression, boost/clutch, all 21 damage channels, and voxel impact history. |

<div class="visually-hidden" data-agent-text="physics-full-reference">
Exact physics equations & constants in libs/drive:
- Coordinate frame: +X right, +Y up, +Z forward. .carbin visual meshes use -Z forward and are mirrored on GPU upload.
- Outer step: kStep = 1/120 s (120 Hz); substeps_for(dt, hz) = max(1, ceil(min(dt, 0.1) * hz - 1e-9)) -> 3 substeps at 360 Hz.
- Suspension: probe_height = 1.0 m; 5-pass raycast rejects dot(normal, up) < 0.17 (kWheelMinNormalUp) and step penetration > 0.30 m (kWheelMaxStepInto, kTyreMaxCompression = 0.06 m). Bumpiness 9 noise types (1 HeightGrid, 2 Simplex, 3 Ridges, 4 RidgesAndBumps, 5 Simplex4, 6 Simplex4Power, 7 Simplex4Abs, 8 Simplex3Multiplied, 9 SinWave) low-pass filtered tau = 25 ms. Springiness uses 3-sample moving-average ring buffer gated by spring_norm_y_cutoff (0.707) and spring_speed_cutoff (4.0 m/s). Bumpstop max force capped at 2.5*m*g, damped by closing speed along ground normal. Airborne gravity: per_tyre_off_gravity_scale = 1.05, airborne_gravity_scale = 1.15. Surface caps slew tau = 80 ms, airborne hold 0.25 s.
- Tyre law: sigma = (omega * r - vx) / max(|vx|, slip_speed_floor); alpha = atan2(vy, max(|vx|, slip_speed_floor)) * 180/pi; sig_pk = longitudinal.peak_slip(kgf, stretch); alpha_pk = clamp(lateral.peak_slip(kgf, stretch), 4, 18); alpha_norm = lerp(alpha_pk, off_road_peak_sa, off_roadness); sx = sigma/sig_pk; sy = alpha/alpha_norm; s = max(hypot(sx, sy), 1e-4); Fx = mu_x(s*sig_pk)*(sx/s)*N*kx; Fy = -mu_y(s*alpha_pk)*(sy/s)*N*ky. Implicit wheel inertia: J_eff[i] = wheel_inertia + reflected * weight[i] + dt * r[i] * max(0, dFx/domega).
- Driveline & engine: closed-throttle engine braking ramps -1.0x at max(800, idle_rpm) to -2.63x at redline_rpm. Rev limiter cuts throttle for 40 ms without opening turbo BOV. Turbo/supercharger boost uses 15 Hz pressure filter. AWD open torque weights: 0.5 * (1 - rear_split) * R_rear / (rear_split * R_front + (1 - rear_split) * R_rear) front and symmetric rear. Coupled 4x4 active-set solve_4x4() across front, rear, and center LSDs (up to 4 inner active-set iterations x 2 outer clutch passes, RelVelClamp in rpm * pi/30).
- Steering & brakes: init_steer_curve() precomputes 31 samples up to 150 mph via 6 fixed-point lateral load-transfer passes, evaluated by 4-point Catmull-Rom cubic spline. init_brakes() runs 6 fixed-point longitudinal load-transfer passes at 50/80/200 mph plus 10-sample Catmull-Rom decel table. ABS uses up to 8-sample slip ring buffer and 40 ms recovery. TCS stage 1 rate-limits cut (15 ms attack / 45 ms recovery) with YawMinAngleForTCS..YawMaxAngleForTCS fade; stage 2 trims wheel omega during GearState::kLaunch. STM applies +amt outside / -0.5*amt inside above StabilityManageSpeed, capped near -0.9 slip when ABS is off. FrictionTorqueMod blends over speed^2 in [64, 225] (8..15 m/s).
- Aero: 3D quadratic drag (body + front/rear part + drafting + damage + high-speed ramp + surface AeroDragScale), axle lateral drag, vertical drag, front/rear downforce with pitch AoA falloff max(0, 1 - |atan2(vy, vz)| / aero_zero_df_rad) applied at axle lever arms z_f, z_r.
- Collision: MeshGround Bvh4Node (128 B) + TriPacket4 (176 B) serialized via serialize_bvh4()/deserialize_bvh4(); Bvh8Node (256 B) + TriPacket8 (352 B) via bvh8_avx2.asm (x86-64 AVX2+FMA+BMI1) and bvh8_neon.S (ARM64 NEON). Body spheres resolve restitution + speed-blended friction (10..40 mph) + push-out + world_torque_scale (0.55, 0.65, 0.55); GimbalLock activates past cos0=0.87 / cos1=0.82.
- Damage: EDamageDifficulty {Cosmetic=0, Limited=1 (0.5 ModFullDamage), Simulation=2 (over-rev +150 RPM at 0.3/s, sputter >0.3)}. 11 List_DamageModDef rows (MPH * 0.44704 -> m/s), 7 car-local falloff boxes (BodyCenter, Front, Rear, WheelFL/FR/RR/RL), 21 rewind-serialized channels. VoxelDamageGrid: 10x10x10 (1000 cells x 8 floats = 32,000 bytes), Schlick falloff max 0.95, exact rewind_corner_damage inverse, kGlassBreakThreshold = 0.005.
- AI: AiCapacity 40 bins at 2.5 m/s (floor(0.4*v)), AiYawGain 20 bins at 5 m/s, slope_curvature = 0.75, friction-circle braking full * sqrt(1 - min(v_lim^2 / v_c^2, 1)). CLI flags: --ai-mode stock|fair|hard, --no-rubberband, --rubberband-strength 0..150, --rubberband-catchup 0..150, --rubberband-slowdown 0..150.
- UDP Telemetry: kFm7DashSize = 311 bytes, kFh4HorizonSize = 324 bytes (232 B Sled + 12 B Horizon gap + Dash), default target 127.0.0.1:5300.
</div>
