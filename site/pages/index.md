---
title: Overview
section: Start
order: 1
description: Documentation for Shift Engine, a clean-room C++20 multi-game racing engine (Vulkan 1.3, Metal 3 / MoltenVK, DirectX 12, WebGPU) supporting your own Xbox 360 copies of Forza Horizon, Forza Horizon 2, and Forza Motorsport 3 across desktop, handheld, mobile, and browser targets.
---

# Shift Engine

A clean-room C++20 multi-game racing engine (**Vulkan 1.3**, **Metal 3 / MoltenVK**, **DirectX 12**, and **WebGPU**) for running your own retail Xbox 360 copies of *Forza Horizon* (2012), *Forza Horizon 2* (2014, Xbox 360 + TU2), and *Forza Motorsport 3* (Disc 1 + Disc 2) — with *Forza Motorsport 4* bring-up underway — across Windows, Linux, the Steam Deck, Apple Silicon Macs, Android, and desktop WebGPU browsers.

{{release}}

Shift Engine is not an emulator or a binary recompiler. It mounts retail `.iso` images (XGD3/XGD2/XISO), Disc 2 STFS packs, Title Updates, or extracted disc folders directly through a layered zero-extraction VFS and runs the archives, models, textures, worlds, UI scenes, audio banks, videos, and databases natively in C++20. Release packages contain **no game files and no game code**: you supply your own copy. See [Legal](legal.md).

## Supported titles

| Title (`--game`) | Status | Disc & overlay inputs | Verified capabilities |
| --- | --- | --- | --- |
| ***Forza Horizon* (`fh1`)** | **Playable** | Retail `.iso` or extracted disc + optional TU v4 / DLC STFS | Full Colorado open world, career, Horizon Rally, 1000 Club, 24h sky, GPU-driven `WorldGpu`, Anark UI4, radio, mods, Android APK & WebGPU `/play/`. |
| ***Forza Horizon 2* (`fh2`)** | **Playable** | Direct zero-extraction XGD3 `.iso` + optional TU v2 (`--tu`) | Continuous 120 m `Anthem` streaming across 6 hubs, volumetric 24h sky, off-road surfaces, 5 `.fcx` Showcases, Road Trips, Bucket Lists, Perks, `MultiGameShell`, retail `.str` localization (100% cars/tracks), FMOD `FSB4`/XMA2 audio, WMV9 intros. |
| ***Forza Motorsport 3* (`fm3`)** | **Playable** | Disc 1 `.iso`/dir + zero-extraction Disc 2 STFS (`--disc2`) | 510 cars & 145 track ribbons (incl. Fujimi Kaido, Le Mans, Laguna Seca, Maple Valley), `surfaceTypes.xml` (53 surfaces), multi-class LMP1/GT2 blue-flag AI, Rewind, Pit Stops, 1,000-layer Livery Editor, live 512×128 Rearview Mirror RTT & 3D `DigitalGauges`, XPR cubemaps, 3-cascade CSM, Photo Mode, Replay Director, `MultiGameShell`, retail `.str` localization (100% cars/tracks), `FSB4`/XMA2 audio, Bink 1 intros. |
| ***Forza Motorsport 4* (`fm4`)** | **Bring-up** (`descriptor-only`) | Registered in `TitleRegistry` (`4D530910`) | Layout preset (`Forza360Layout::fm4`), `MultiTodIblLightingModel` and `HandlingPolicyKind::kMotorsportPirelli` seams in place; disc census and live oracle bring-up not yet started. |
| **`demo_arcade`** | **Playable (CI reference)** | None (100% synthetic) | Zero-ForzaTech non-Forza arcade oval cartridge verifying engine core decoupling in CI (`--game demo_arcade`). |

## Screenshots

Captured in **Shift Engine v0.3.0** (`ultra` preset, 1080p) using a retail *Forza Horizon* disc. Click any image to view full size.

<div class="gallery">
  <figure class="gallery-hero">
    <a href="screenshots/colorado-sunset-race.jpg"><img src="screenshots/colorado-sunset-race.jpg" alt="8-car Red Rock sunset race in Shift Engine v0.3.0" loading="eager"></a>
    <figcaption>8-car Red Rock sunset race — calibrated 24-hour sky/TOD lighting, cascaded shadows, and UI4 race HUD</figcaption>
  </figure>
  <figure>
    <a href="screenshots/colorado-highway-race.jpg"><img src="screenshots/colorado-highway-race.jpg" alt="Midday Colorado mountain highway race in a Ferrari 458 Spider" loading="lazy"></a>
    <figcaption>Midday Colorado highway — 4-tier World PVS/LOD, extended tree &amp; terrain shadows, and multi-car race AI</figcaption>
  </figure>
  <figure>
    <a href="screenshots/cockpit-view.jpg"><img src="screenshots/cockpit-view.jpg" alt="Cockpit view inside a Ferrari 458 Spider" loading="lazy"></a>
    <figcaption>Cockpit view — backlit instrument gauges, animated driver hands, and 3-band rear/side mirrors</figcaption>
  </figure>
  <figure>
    <a href="screenshots/colorado-rockies-sunset.jpg"><img src="screenshots/colorado-rockies-sunset.jpg" alt="Golden-hour Rockies vista with SRT Viper GTS" loading="lazy"></a>
    <figcaption>Golden-hour Rockies — terrain/road blending, reflective lake water, and snow-capped far-ring peaks</figcaption>
  </figure>
  <figure>
    <a href="screenshots/colorado-night-drive.jpg"><img src="screenshots/colorado-night-drive.jpg" alt="Night driving in a Nissan Skyline GT-R" loading="lazy"></a>
    <figcaption>Night driving — volumetric headlights, glowing taillights, starfield sky, and roadside spectators</figcaption>
  </figure>
</div>

## Quick links

- **Play in browser:** Open [`/play/`](play/) (WebAssembly SIMD128 + WebGPU) to import your own *Forza Horizon* `.iso` locally in OPFS and drive with zero install.
- **Get started:** [Install](install.md) on Windows, Linux / Steam Deck, macOS, Android or WebGPU browsers, including multi-game launcher and CLI flags (`--game`, `--disc2`, `--tu`).
- **What works:** [Features](features.md) covers [multi-game support](features.md#multi-game-support) (FH1, FH2, FM3, FM4 bring-up), driving physics, vehicle damage, AI, audio & FMV decoders, worlds & circuits, UI4 & `MultiGameShell`, wheels, DualSense, OpenTrack, Photo Mode, replays and achievements.
- **Customize:** [Modding](modding.md) documents title-scoped `mods.toml` / `mod.toml`, database patches, live texture reload, custom radio stations, per-title save isolation and LAN sync.
- **For developers:** Deep technical references covering [Architecture & libraries](architecture.md), [Vehicle physics, tyres, damage & AI](physics.md), [Renderer, RHI & shaders](rendering.md), [Formats & disc streaming](formats.md), [Real-time audio & UI4](audio-and-ui.md), [Performance & benchmarks](performance.md), and [Building from source](building.md).

## Requirements

| | |
| --- | --- |
| Game files | Your own lawfully acquired retail Xbox 360 `.iso` (XGD3/XGD2/XISO) or extracted disc folder for FH1, FH2 (360), or FM3. Optional overlays: FH1 Title Update v4 / DLC STFS, FH2 Title Update v2 (`--tu`), and FM3 Disc 2 Content Install Disc STFS (`--disc2`) |
| Systems | Windows 10/11 (x64); Linux or SteamOS 3.7+ (x86-64, glibc 2.38+); macOS 13.3+ (Apple Silicon); Android 10+ (arm64, API 29+); Chrome 113+ / Edge 113+ (WebGPU) |
| Graphics | Vulkan 1.3 or DirectX 12 on Windows; Vulkan 1.3 on Linux/Steam Deck; Metal 3 / Vulkan via bundled MoltenVK on macOS; Vulkan 1.1+ (system or bundled Mesa Turnip) on Android; WebGPU in browser |
| Disk space | Zero-extraction streaming from `.iso` / STFS for FH2 and FM3; compact `colorado.index` and user state (~500 MB) for FH1 (~8 GB only if running optional offline `carbake`/`soundbake`) |
| Optional | FFmpeg on `PATH` for the launcher's Custom Radio Station Builder or optional offline `soundbake` (stock disc XMA2 engine audio decodes in-process) |

{{features}}

## What is in the repository

The title-agnostic engine libraries (`libs/`), isolated per-title game modules (`games/`: `fh1`, `fh2`, `fm3`, `demo_arcade`), unified runtime (`apps/carview`), multi-game GUI launcher (`apps/launcher`), optional offline tools (`carbake`, `soundbake`, `profile-import`), synthetic unit tests (`tests/`), packaging and audit tools (`tools/`), and this site + WebGPU player (`site/`). It does **not** hold retail game files, extracted assets, disassembly or generated translations.
