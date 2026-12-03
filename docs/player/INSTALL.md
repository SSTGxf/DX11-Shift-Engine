# Installing shift-engine

`shift-engine` is a native, cross-platform engine that plays Forza Horizon (2012)
from your own copy of the game files on **Windows**, **Linux / Steam Deck**,
**macOS**, **Android**, and **WebGPU desktop browsers**. Release packages contain
only the engine's own programs — zero game files and zero game code.

## What you need

- **Your own game files.** Your retail `.iso` image (XGD3, XGD2, or trimmed XISO)
  or extracted disc folder holding `media/` and `default.xex`. Optionally, your
  Title Update v4, DLC STFS/offer packages, UDLC v1.2, or Forza Horizon XE
  folders. `shift-engine` never downloads game files and cannot play without
  yours.
- **A modern GPU:** Vulkan 1.3 or DirectX 12 on Windows, Vulkan 1.3 on Linux /
  Steam Deck, Metal 3 / MoltenVK on Apple Silicon macOS, Vulkan 1.1+ (system or
  bundled Mesa Turnip) on Android, or WebGPU in Chrome/Edge 113+.
- **Compact local index (~500 MB):** Vehicles stream directly from your disc
  without a multi-gigabyte car bake (`carbake`/`soundbake` are optional and
  require up to ~8 GB if used).
- **Optional: FFmpeg** on PATH for the Launcher's Custom Radio Station Builder
  (stock disc XMA2 audio decodes in-process).

## Unified GUI Launcher (Recommended — Zero Python/Qt Required)

Every desktop release bundles **`shift-launcher`**, a native SDL3 + Vulkan GUI
launcher with no Python or Qt runtime dependency:

- **One-Click Setup & Disc Verification:** Drag and drop your `.iso` image or
  extracted disc folder onto the launcher (or pick it on the **Setup** tab). The
  launcher verifies required files (`media/tracks/colorado/bin.zip`,
  `media/db/gamedb.slt` SHA-256, `media/cars/`), writes `play.txt`, and builds
  `colorado.index` with a live progress bar — no multi-gigabyte car bake needed.
- **Play, Hardware Advisor & Synced Settings:** Detects your GPU, VRAM, Vulkan
  version, CPU cores/threads, and display refresh rate, and keeps graphics
  preset, resolution, window mode, backend, VSync, and FPS cap bidirectionally
  in sync with in-game `settings.txt` (<kbd>F6</kbd>).
- **Portable Mode:** Drop an empty `portable.txt` next to `shift-launcher`
  (or next to `Shift Engine.app` on macOS, or toggle **Portable** in the
  launcher) to keep `play/`, `drive/` saves, `mods/`, `state/`, and
  `settings.txt` in a self-contained `data/` folder beside the launcher.
- **Add to Steam:** Writes a non-Steam shortcut into Steam's `shortcuts.vdf`
  (keeping a `.shift-backup`) and a Linux desktop entry for Steam Deck Gaming
  Mode.
- **DLC, Title Update v4, UDLC v1.2 & Forza Horizon XE:** Verify and import
  player-owned STFS containers (`CON`/`LIVE`/`PIRS`) or extracted folders.
- **Saves, Mods, Custom Radio, Wheels, Self-Updater & Android Wi-Fi Sync:**
  Manage career profiles and read-only **PinyonShift** / Xenia imports, toggle
  mods (`mods.toml`), build custom radio stations, calibrate separate USB wheels
  and pedals, check GitHub Releases for updates, and sync to Android over LAN.

---

## Windows

1. Unzip `shift-engine-windows-<version>.zip` to a writable folder (e.g.
   `D:\ShiftEngine`).
2. Run **`shift-launcher.exe`** (or run `.\setup.ps1 D:\fh1\disc` from
   PowerShell if you prefer the CLI).
3. On the **SETUP** tab, drop your extracted disc folder and click **RUN SETUP**.
4. Click **PLAY COLORADO NOW** (or run `carview.exe` directly).

Default data folder: `%APPDATA%\shift-engine\` (or `.\data\` in Portable Mode).

## Linux and Steam Deck

Requires glibc 2.38+ (SteamOS 3.7+, Ubuntu 24.04, Fedora 39+) and ALSA/PipeWire/PulseAudio.

1. Unpack `shift-engine-linux-<version>.zip` (e.g. `~/shift-engine`).
2. Run **`./shift-launcher`** (or `./setup.sh ~/fh1/disc` from a terminal).
3. Complete **SETUP**, then click **ADD TO STEAM** on the **PLAY** tab.
4. On Steam Deck, return to **Gaming Mode** and launch **Shift Engine** from
   **Non-Steam** — Steam Input maps the built-in controls automatically.

Default data folder: `~/.local/share/shift-engine/` (or `./data/` in Portable Mode).

## macOS (Apple Silicon & Intel)

Runs natively on macOS 13.3+ using Vulkan over Metal via **MoltenVK**
(`VK_KHR_portability_enumeration` and `VK_KHR_portability_subset`).

1. Unzip `shift-engine-macos-<version>.zip` and move **`Shift Engine.app`** to
   `/Applications` (or any writable folder).
2. On first launch, approve the unsigned bundle in **System Settings -> Privacy
   & Security -> Open Anyway**.
3. Open **`Shift Engine.app`** (bundled `libMoltenVK.dylib` is discovered
   automatically inside `Shift Engine.app/Contents/Frameworks`, or from
   Homebrew `/opt/homebrew/lib`).
4. Complete **SETUP** and click **PLAY COLORADO NOW**.

### macOS Keyboard Shortcuts

| Action | Shortcut |
| --- | --- |
| Open Settings Overlay | `Cmd + ,` |
| Toggle Fullscreen | `Ctrl + Cmd + F` |
| Open Photo Mode | `Cmd + Shift + P` |
| Bug Bookmark (Playtest Mode) | `Cmd + Shift + B` |
| Step Time of Day / Trainer | `Cmd + T` |
| Quit | `Cmd + Q` |

Default data folder: `~/Library/Application Support/shift-engine/` (or place
`portable.txt` beside `Shift Engine.app` for a self-contained `data/` folder).

## Android (Phones, Tablets & Handhelds — e.g. Odin 2 Portal)

Supports arm64 Android 10+ (API 29+) devices with Vulkan 1.1+. `shift-drive-arm64.apk`
includes a launcher-first on-device **Setup** screen (`SetupActivity`) as well as
LAN Wi-Fi Sync.

### On-Device Setup or LAN Wi-Fi Sync

- **On-device setup (no PC required):** Install `shift-drive-arm64.apk`, open
  **Shift Drive**, and select your `.iso` image or extracted disc folder directly
  on your Android device (plus optional Title Update v4 / DLC STFS packages,
  mods, and saves).
- **LAN Wi-Fi Sync (from PC):** Run setup on your PC in **`shift-launcher`**,
  open the **Android** tab, and click **Start Wi-Fi Sync Server**. Scan the QR
  code (or run `adb install shift-drive-arm64.apk`), open **Shift Drive**, and
  enter the **6-digit pairing code**. Transfers run directly over your private
  LAN into `Android/data/net.shiftengine.drive/files/play` using resumable HTTP
  Range requests (nothing is uploaded to the internet).

### Android Touch Controls, Presets & Bundled Turnip Driver

- **Multi-Touch Driving HUD:** Appears automatically on first touch and
  **auto-hides** when a physical Bluetooth/USB/built-in gamepad is used (or
  after 20 seconds without touch). Includes steering **Buttons (`<` / `>`)**,
  floating **Virtual Thumbstick**, or **Tilt** steering; analog **Gas**,
  **Brake**, and **Handbrake** pedals plus **Shift `+`/`-`** paddles; top quick
  bar (**Rewind**, **Camera**, **Radio**, **Map**, **Pause**); 2-finger pinch
  zoom; and 7 live touch settings in Pause → Settings.
- **Android Graphics Presets (`--preset` or Pause → Settings):**
  - `low-power`: 540p + VRS, 512px textures, lowest RAM/VRAM usage.
  - `performance-120`: 720p CAS + VRS, 120 Hz display lock + ADPF.
  - `smooth-60`: 720p CAS + 2x MSAA + VRS, 60 fps target.
  - `quality-30`: native 1080p, 2x MSAA, shadows, GTAO, volumetric fog, 30 fps.
  - `ultra`: native 1080p OLED showcase with SSR, high shadows/PCSS, GTAO,
    contact shadows, hex-tiling, and car clearcoat detail.
- **Bundled Mesa Turnip (Adreno GPUs):** `shift-drive-arm64.apk` bundles the
  open-source Mesa Freedreno Turnip driver (loaded rootlessly on Qualcomm Adreno
  GPUs via `libadrenotools` with automatic fallback to the system Vulkan driver
  on non-Adreno GPUs). Custom Turnip folders can also be placed under
  `Android/data/net.shiftengine.drive/files/state/drivers/turnip/`.

## Web Browser (WebGPU, Zero Install)

Open **[arcanite24.github.io/shift-engine/play/](https://arcanite24.github.io/shift-engine/play/)**
in Chrome 113+ or Edge 113+, drop your retail `.iso` locally into your browser's
Origin Private File System (OPFS), optionally add Title Update v4 / DLC STFS
packages or import a save ZIP, and click **Play**. Nothing is uploaded to any
server.

---

## Controls

| Action | Keyboard | Gamepad | Touch HUD |
| --- | --- | --- | --- |
| Throttle | `W` / `Up` | Right Trigger | `GAS` pad |
| Brake / Reverse | `S` / `Down` | Left Trigger | `BRK` pad |
| Steer | `A`/`D` or `Left`/`Right` | Left Stick | `<`/`>` or Stick/Tilt |
| Handbrake | `Space` | `A` | `HB` pad |
| Shift Up / Down | `E` / `Q` | `B` / `X` | `+` / `-` paddles |
| Rewind | `Backspace` / `Y` | `Y` | `RW` chip |
| Camera | `V` | `RB` | `CAM` chip |
| Radio Station | `,` / `.` | D-Pad Left/Right | `RAD` chip |
| World Map | `M` | `Back` | `MAP` chip |
| Pause Menu | `Esc` | `Start` | `II` chip |
| Live Settings | `F6` (`Cmd+,` on macOS) | Pause -> Settings | Pause -> Settings |
| Achievements | `F7` | Pause -> Achievements | Pause -> Achievements |
| Photo Mode | `P` (`Cmd+Shift+P` on macOS) | Pause -> Photo Mode | Pause -> Photo Mode |
| Screenshot PNG | `F8` | — | — |

## Settings & Troubleshooting

Settings are stored in `settings.txt` in your user folder (or `data/settings.txt`
in Portable Mode). Command-line flags override `settings.txt`, and
`--save-settings` persists your current options.

- **"no play folder found"**: run **SETUP** in `shift-launcher` or pass `--play <dir>`.
- **Vulkan error / low FPS**: check the **THIS PC - HARDWARE ADVISOR** card in
  `shift-launcher` and apply the recommended preset or update your GPU driver.
- **Android Wi-Fi Sync cannot find PC**: ensure both devices are on the same
  private Wi-Fi network and allow TCP port `47615` and UDP port `47616` in your
  local firewall.
