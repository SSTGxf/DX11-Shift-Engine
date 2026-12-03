---
title: Audio & UI4
section: Technical
order: 5
description: Visual and technical guide to Shift Engine's lock-free 48 kHz real-time audio engine (XMA2, engine DSP, FEV1, 3D acoustics, radio) and Anark UI4 scene / 4K vector font renderer.
---

# Real-time audio & UI4

Both real-time audio (`libs/audio`) and UI4 scene rendering (`libs/fh1data` + `apps/carview/ui.h`) are strictly decoupled from platform I/O, enabling deterministic offline verification (`--audio-out`, `--menu-png`) alongside live gameplay.

{{diagram:audio-ui-arch|Left: lock-free 48 kHz audio render thread with TripleBuffer/SPSC queues and off-thread XMA2 decoders. Right: 4K UI4 texture atlas band partitioning feeding the single-pass 96-byte instanced GPU renderer.}}

## Subsystem highlights

<div class="cards">
  <div class="card">
    <p class="card-title">In-process XMA2 &amp; engine punch DSP</p>
    <p>Decodes FSB4/XMA2 banks off-thread (bundled FFmpeg XMA2 decoder, zero CLI dependency), crossfades RPM/load/throttle XML loops, and applies retail-matched <strong>100–250 Hz low-mid punch DSP</strong> plus per-car AI/traffic engine players.</p>
  </div>
  <div class="card">
    <p class="card-title">FEV1 envelopes, acoustics &amp; radio</p>
    <p>Evaluates FEV1 DSP (Lowpass, Tremolo, Flange, SpeakerLevel, Compressor), 39 mix snapshots, 12-slot burble/backfire pools (synced to exhaust flames), 615-pair surface collisions, 3D <code>AMB_Quads</code> (64 m hash, Doppler, tunnels), and all 3 disc radio stations via <code>dr_mp3</code>.</p>
  </div>
  <div class="card">
    <p class="card-title">Anark UI4 scenes &amp; 11 vector fonts</p>
    <p>Parses <code>.bgf</code>/<code>.bsg</code>/<code>.fbf</code> hierarchies (<code>SUPER_STACKER</code> lists, 9-slice <code>BigPane01</code>, dual-texture masks), all 11 retail vector fonts (<code>A..E</code>, <code>SYM</code>, <code>DG1..DG5</code>), CJK bitmap fonts, and a pre-baked <code>512×512</code> stroke SDF atlas.</p>
  </div>
  <div class="card">
    <p class="card-title">4K atlas bands &amp; multi-aspect hit-testing</p>
    <p>Dedicated glyph rows (<code>0..1023</code>, up to 192 px buckets with active-frame eviction guard) prevent thumbnail streaming from ever blurring menu text. Scales uniformly across 4:3, 16:10, 16:9, ultrawide, and portrait with exact inverse hit-testing.</p>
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
