---
title: Audio & UI4
section: Technical
order: 5
description: Visual and technical guide to Shift Engine's lock-free 48 kHz real-time audio engine (FEV1 0x3700/0x4000, FSB4/XMA2, Bink 1 & WMV9 decoders) and multi-game Anark UI4, MultiGameShell, .str localization, and DigitalGauges.
---

# Real-time audio & UI4

Both real-time audio (`libs/audio`) and UI rendering (`libs/ui`, `libs/fh1data`, `apps/carview/ui.h`, `apps/carview/multi_game_shell.h`) are strictly decoupled from platform I/O, enabling deterministic offline verification (`--audio-out`, `--menu-png`) alongside live gameplay across FH1, FH2, and FM3.

{{diagram:audio-ui-arch|Left: lock-free 48 kHz audio render thread with TripleBuffer/SPSC queues and off-thread XMA2 decoders. Right: 4K UI4 texture atlas band partitioning feeding the single-pass 96-byte instanced GPU renderer.}}

## Subsystem highlights

<div class="cards">
  <div class="card">
    <p class="card-title">Multi-version <code>FEV1</code>, <code>FSB4</code>/XMA2 &amp; FMV decoders</p>
    <p>Parses <code>FEV1</code> <code>0x3500</code>/<code>0x3700</code> (FM3) and <code>0x4000</code> (FH1/FH2), decodes retail <code>FSB4</code>/XMA2 engine loops and FM3 loose <code>.xma</code> music off-thread (bundled FFmpeg XMA2 decoder, zero CLI dependency), applies retail-matched <strong>100–250 Hz low-mid punch DSP</strong>, and includes clean-room Bink 1 (<code>.bik</code>) &amp; WMV9 (<code>.wmv</code>) intro decoders.</p>
  </div>
  <div class="card">
    <p class="card-title">FEV1 envelopes, acoustics &amp; radio</p>
    <p>Evaluates FEV1 DSP (Lowpass, Tremolo, Flange, SpeakerLevel, Compressor), 39 mix snapshots, 12-slot burble/backfire pools (synced to exhaust flames), 615-pair surface collisions, 3D <code>AMB_Quads</code> (64 m hash, Doppler, tunnels), and FH1/FH2 disc radio stations via <code>dr_mp3</code> with VO ducking.</p>
  </div>
  <div class="card">
    <p class="card-title">Anark UI4, <code>.str</code> localization &amp; <code>DigitalGauges</code></p>
    <p><code>AnarkUiRuntime</code> (<code>libs/ui</code>) parses <code>.bgf</code>/<code>.bsg</code>/<code>.fbf</code> hierarchies across FH1, FH2, and FM3 (including 151+ FM3 <code>DigitalGauges</code> rendered live onto 3D cockpit LCD quads via <code>DigitalGaugeRttHost</code>), 45 <code>.dt</code> Loop-Blinn vector fonts, 18 CJK bitmap fonts, and <code>StringTableResolver</code> retail <code>.str</code> tables (100% FM3 &amp; FH2 car/track resolution).</p>
  </div>
  <div class="card">
    <p class="card-title"><code>MultiGameShell</code> &amp; 4K multi-aspect atlas</p>
    <p>Interactive FH2/FM3 shell (Main Menu, Event/Hub Picker with live hot-reload, Garage, Upgrade &amp; Tuning Shop, 1,000-layer Paint &amp; Vinyl Livery Editor, Pre-Race, 3-2-1-GO → Post-Race Rewards) backed by <code>AspectLayout</code> (4:3, 16:10, 16:9, ultrawide, portrait), <code>PromptGlyphMapper</code>, and 4K glyph atlas rows (<code>0..1023</code>, up to 192 px buckets).</p>
  </div>
</div>

## Offline inspection flags

Render any audio mix or UI4 screen headlessly without opening a window:

```sh
# Offline 48 kHz stereo WAV capture (same DSP graph as live audio thread)
carview --play <dir> --headless --audio-out out.wav --audio-mix --seconds 5

# Offline UI4 menu, HUD, map, career, and screen captures
carview --play <dir> --menu-png menu.png
carview --play <dir> --map-png map.png --career-png career.png
```

<div class="visually-hidden" data-agent-text="audio-ui-details">
Audio headers (libs/audio/include/audio/): audio_engine.h (AudioEngine 48 kHz, block_frames=480 / 10 ms, target_buffer_frames=2400 / 50 ms, render_offline, TripleBuffer & SPSC command/retire queues, AudioTelemetry with backfire_count & codriver_completed_cues), rt.h, fsb4.h, xma_decode.h, engine_sound.h, engine_player.h, xml.h, fev.h, sfx_engine.h (405 FEV/FSB4 + 429 ui4audio samples), snapshots.h (39 snapshots, 21 categories), world_acoustics.h (4675 .soundscape tiles, 1318 reverb zones, 1745 ambience zones, 62 AMB_*.fev beds, 64 m spatial hash, CarDspMode Off/Rewind/Countdown/Cockpit), radio.h, radio_dj.h, runtime_radio.h, user_music.h, satnav_vo.h, codriver_vo.h, vo_player.h (344 triggers, 702 samples).
UI4 headers: libs/fh1data/include/fh1data/ui_scene.h (.bgf/.bsg/.fbf, SUPER_STACKER, BigPane01 9-slice), vfont.h (11 roles: A, B, C, D, E, SYM, DG1..DG5 via fontmap.xml), cjk_font.h (CHTB/CHSB/JPB/KORB); apps/carview/ui.h (96-byte ui::Instance with Kind: kRoundRect=0, kLine=1, kArc=2, kGlyph=3, kImage=4, kImageMasked=5; flags kMaskBorderTransparent, kMaskRepeat, kUiFlagFullscreen, kUiFlagFullscreenCover, kUiFlagFullscreenX, kUiFlagAdditive, kUiFlagUvXform; StrokeSdfAtlas 512x512 R8_UNORM 8x8 grid of 64x64 cells; 4096x4096 RGBA8 atlas partitioned into rows 0..1023 glyph cache, rows 1024..2047 persistent HUD/UI4 chrome, rows 2048..4095 LRU transient artwork; identical GPU shaders/ui.frag and CPU rasterize() paths).
</div>
