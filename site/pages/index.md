---
title: Overview
section: Start
order: 1
description: Documentation for Shift Engine, a native C++20 clean-room engine (Vulkan 1.3, Metal 3, DirectX 12, WebGPU) for playing your own copy of Forza Horizon (2012) on Windows, Linux, the Steam Deck, macOS, Android and WebGPU browsers.
---

# Shift Engine

A native C++20 clean-room engine (Vulkan 1.3, Metal 3, DirectX 12, and WebGPU) for playing your own copy of *Forza Horizon* (2012, Xbox 360) on Windows, Linux, the Steam Deck, Apple Silicon Macs, Android, and desktop WebGPU browsers.

{{release}}

Shift Engine is not an emulator or a binary recompiler. It reads the archives, models, textures, world geometry, UI scenes, audio banks and database directly from your own retail `.iso` or extracted disc and runs them natively on a clean-room C++20 engine. Release packages contain **no game files and no game code**: you supply your own copy. See [Legal](legal.md).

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

- **Play in browser:** Open [`/play/`](play/) (WebAssembly SIMD128 + WebGPU) to import your own `.iso` locally in OPFS and drive with zero install.
- **Get started:** [Install](install.md) on Windows, Linux / Steam Deck, macOS, Android or WebGPU browsers.
- **What works:** [Features](features.md) covers physics, vehicle damage, AI rubberbanding controls, audio, Colorado career and DLC, UI4, shadow draw distance, controllers, wheels, DualSense, OpenTrack, Photo Mode, replays and achievements.
- **Customize:** [Modding](modding.md) documents `mods.toml` / `mod.toml`, database patches, live texture reload, custom radio stations, save isolation and LAN sync.
- **For developers:** Deep technical references covering [Architecture & libraries](architecture.md), [Vehicle physics, tyres, damage & AI](physics.md), [Renderer, RHI & shaders](rendering.md), [Formats & disc streaming](formats.md), [Real-time audio & UI4](audio-and-ui.md), [Performance & benchmarks](performance.md), and [Building from source](building.md).

## Requirements

| | |
| --- | --- |
| Game files | Your own lawfully acquired retail `.iso` image (XGD3/XGD2/XISO) or extracted disc folder holding `media/` and `default.xex`. Optional: your Title Update v4 and DLC STFS packages |
| Systems | Windows 10/11 (x64); Linux or SteamOS 3.7+ (x86-64, glibc 2.38+); macOS 13.3+ (Apple Silicon); Android 10+ (arm64, API 29+); Chrome 113+ / Edge 113+ (WebGPU) |
| Graphics | Vulkan 1.3 or DirectX 12 on Windows; Vulkan 1.3 on Linux/Steam Deck; Metal 3 / Vulkan via bundled MoltenVK on macOS; Vulkan 1.1+ (system or bundled Mesa Turnip) on Android; WebGPU in browser |
| Disk space | Compact `colorado.index` and user state (~500 MB) when streaming cars directly from disc; ~8 GB only if running the optional offline `carbake`/`soundbake` tools |
| Optional | FFmpeg on `PATH` for the launcher's Custom Radio Station Builder or optional offline `soundbake` (base disc audio decodes XMA2 in-process) |

{{features}}

## What is in the repository

The engine libraries (`libs/`), runtime (`apps/carview`), native GUI launcher (`apps/launcher`), optional offline tools (`carbake`, `soundbake`, `profile-import`), synthetic unit tests (`tests/`), packaging and benchmark tools (`tools/`), and this site + WebGPU player (`site/`). It does **not** hold retail game files, extracted assets, disassembly or generated translations.
