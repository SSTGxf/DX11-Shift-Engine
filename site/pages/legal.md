---
title: Legal
section: Project
order: 1
description: Clean-room policy, bring-your-own-disc requirements, automated provenance and binary-content verification, and licences for Shift Engine.
---

# Legal

Shift Engine distributes only independently written C++20 source code, shaders, build scripts, tools and documentation. Releases do **not** include *Forza Horizon*, *Forza Horizon 2*, *Forza Motorsport 3*, *Forza Motorsport 4*, extracted assets, executable modules, title updates, DLC packages, generated translations or any game data.

## Bring your own disc

To play, you supply your own lawfully acquired Xbox 360 retail `.iso` images or extracted disc folders (*Forza Horizon*, *Forza Horizon 2*, or *Forza Motorsport 3*), plus any Disc 2 Content Install Discs, Title Updates, or DLC STFS packages you own.

- Shift Engine mounts `.iso` images and STFS packages read-only in memory (or builds local derived indexes such as `colorado.index` on your machine) and never modifies your discs.
- Nothing downloads, uploads, shares or helps locate copyrighted game files.
- Any locally cached indexes, `.shiftbake` files, or decoded audio banks derived from your discs must remain on your own devices.

## Independent implementation policy

Engine code and shaders under `libs/`, `apps/` and `tests/` are independently authored in C++20 and GLSL/WGSL rather than copied from disassembly, decompiler output or generated recompilation code.

- Engine source files never contain disassembly listings, decompiler output, guest function symbols or generated translation macros (`ctx.*`, `REX_LOAD_*`, `PPC_FUNC`). Format specifications and offline RE workbench scripts under `docs/` and `tools/re/` may record technical analysis notes without embedding retail game data.
- Unit tests run on synthetic bytes created in code; corpus checks that validate behavior against a disc read only from local environment variables (`SHIFT_GAME_ROOT*`, `SHIFT_STATE_ROOT`) and never write game data into the repository.

## Verification checks

Two automated checks enforce these boundaries:

- **Source provenance (`tools/check-provenance.py`):** Runs in CI on every push and pull request. Scans tracked engine sources (`libs/`, `apps/`, `tests/`) and fails if any guest function symbol or generated-code register/macro pattern appears.
- **Release binary-content check (`tools/check-binary-content.py`):** Inspects every file in a built release folder or `.zip` archive (run via `tools/package.py --check --game-root <disc>`) for provenance text, retail game filenames or container headers (XEX, XPR, SQLite), PowerPC instruction sequences (`blr` / `mflr r0`), and 32-byte content-hash fingerprints against your game tree. See [docs/RELEASE_CHECK.md](https://github.com/arcanite24/shift-engine/blob/main/docs/RELEASE_CHECK.md).

## Do not redistribute

- Disc images, `default.xex`, title updates (`default.xexp`), DLC containers or extracted `media/` files.
- Baked `.shiftbake` files, decoded stock engine sound banks or screenshots/captures derived from retail game assets in pull requests.
- Modified release archives bundling retail game content.

## Licence and third-party notices

Independently written code in this repository is licensed under the [GNU General Public License v3.0 or later](https://github.com/arcanite24/shift-engine/blob/main/LICENSE). That licence covers only Shift Engine's own code and grants no rights to *Forza Horizon*, *Forza Motorsport*, or any files you supply.

Third-party libraries fetched at build time (`libmspack` LGPL-2.1, `SDL3` zlib, `Vulkan-Headers` Apache-2.0/MIT, `volk` MIT, `VulkanMemoryAllocator` MIT, `emdawnwebgpu` BSD-3-Clause, `SQLite` public domain, `stb` MIT/public domain, `dr_libs` MIT-0/public domain) are pinned in `cmake/Dependencies.cmake` and documented in [THIRD_PARTY_NOTICES.md](https://github.com/arcanite24/shift-engine/blob/main/THIRD_PARTY_NOTICES.md).

Microsoft, Xbox, Turn 10 Studios, Playground Games, Sumo Digital, *Forza Horizon*, and *Forza Motorsport* are the property of their respective owners. Shift Engine is not affiliated with or endorsed by them. This page describes the project's policy and is not legal advice.
