# ForzaTech 360 Cross-Title Format Deltas (`FORMAT-FORZATECH360-DELTAS`)

> Empirical delta specification comparing **FH1 (2012)**, **FH2 (360, 2014)**, and **FM3 (360, 2009)** based on automated workbench inspection (`RE-05`, `RE-08`, `RE-09`, `RE-25`).

## 1. `.carbin` Vehicle Geometry (`ARCH-12`)

All three titles share the big-endian `header | draw-list block (4, 4, lods, ..., 1) | u32 part_count | parts | 24-byte footer (1,0,1,0,1,0)` envelope.

| Field | FH1 & FH2 (`0x11`/`0x10`) | FM3 (`0x0D`/`0x0B`) |
| --- | --- | --- |
| Part marker (`u32`) | `5` | `2` |
| Part bounds | `9 x f32` (offset, min/max half-extents) | `9 x f32` (identical; rotors may store zeros and derive tight bounds from vertices) |
| Part metadata (`unknown1`) | `28` bytes + `records` + `4` + `shorts` + `12` | `28` bytes + `records` + `4` + `shorts` + `5` (`u32 + u8`) |
| Part name length | `u8` | `u32` |
| Part version (`u32`) | `3` | `2` |
| Vertex pool header | `i32 count, u32 stride, u32 buffer_flag [, u32 buffer_id]` | `i32 count, u32 stride` (no `buffer_flag`/`buffer_id`) |
| Vertex encoding | 28-byte: `snorm16x4` dir+len (scaled by `|half_extent|`), `u16x2` UV0/UV1, `snorm16x4` quat frame, `u8x4` AO | 16-byte (rotors/calipers) or 40-byte (body): `float16x4` unit dir + length in metres, `float16x2` UV0, packed 10-bit signed normal (`+12` in 16B, `+28` in 40B) |
| Subsection header | `5B head`, `8 x f32 uv_transform`, `36B unk1`, `u32+material`, `i32 lod`, `u32 index_type`, `56B unk2`, `2 x u32 ver`, `u32 icnt`, `u32 isz` | `u32 sub_ver(2)`, `5B head`, `u32+material`, `i32 lod`, `u32 index_type`, `60B unk2+ver`, `u32 icnt`, `u32 isz` |
| Post-`lod0_pool` damage tail | `u32 tail_word, u8 damage_flag`, 2x `CarbinDamageBlock` | Absent |

Verified pass rate: **100%** across FH1 (178+ cars), FH2 ISO (218 cars), and FM3 Disc 1 (311 cars, 3,421 carbins, 0 failures).

## 2. `gamedb.slt` SQLite Schema (`RE-08`, `ARCH-09`–`ARCH-11`)

- **FH1 -> FH2:** Strict table superset (`221 -> 260` tables: all 221 FH1 tables preserved, 39 new tables for Road Trips, Perks, Car Challenges, Destination Events, Weather/Radio columns; only 10 shared tables have added columns, 0 removed columns).
- **FH1 -> FM3:** `221 -> 177` tables (163 shared, 14 FM3-only including `List_DigitalGauges`, `ChampSeries`, `Tuning_Options`, `CareerGridOrdering`, `Rewards_CarPartDiscounts`; 58 Horizon open-world tables absent).
  - `Data_Car` omits `IsSelectable` / `IsDrivable` (defaults to `true` when absent).
  - `EventRestrictions` has 2 columns `(EventID, Value)` (no `BucketId`) and extends the 40-bit mask with bits `0` (1B), `1` (0B), `5` (4B), `13` (1B), `23` (2B), `27` (1B), `29` (1B), `31` (1B), `32` (1B), `33` (1B), `36` (1B).
  - All `1,098 / 1,098` retail restriction rows across FH1 (`120`), FH2 (`716`), and FM3 (`262`) decode with zero errors.

## 3. Audio: `FEV1` & Loose `.xma` (`ARCH-29`, `ARCH-30`)

- **FMOD Ex `FEV1` versions:**
  - FH1: `0x00400000` (34/34 banks)
  - FH2: `0x00400000` (47/47 banks)
  - FM3: `0x00370000` (38 banks) and `0x00350000` (1 bank: `tires.fev`; identical structural layout to `0x00370000`, 39/39 banks parse with 0 errors).
- **FM3 Loose Music (`Media/Audio/Music/*.xma`):** Standard little-endian `RIFF`/`WAVE` container with `fmt ` tag `0x0165` (`XMAWAVEFORMAT`, 32-byte chunk: 12-byte header + 20-byte `XMASTREAMFORMAT`, typically 32 kHz stereo) or `0x0166` (`XMA2WAVEFORMATEX`, 52-byte chunk) plus 2048-byte-packetized `data` chunk decoded natively via FFmpeg `AV_CODEC_ID_XMA2`.

## 4. Anark UI4 Scenes & `DigitalGauges` (`RE-25`, `UI-02`)

Measured across all 3 retail discs via `tools/re/ui4-census.py`:

| Title | `UI.zip` Scenes OK | `DigitalGauges` OK | Failures | Total Nodes | Non-Quad Geoms | Unique Contracts | Unique BGF Handlers |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| FH1 | 205 | 0 | 0 | 38,829 | 1,123 | 233 | 7 |
| FH2 (ISO) | 254 | 0 | 0 | 57,247 | 1,160 | 328 | 7 |
| FM3 (D1) | 115 | 154 | 0 | 33,482 | 1,348 | 89 | 3 |

The complete union of BGF action handler hashes across all 317,718 actions on all 3 titles is exactly 7 hashes:
`0x7E4906FD` (`SetProperty`), `0x1195C23B` (`GotoSlide`), `0x5B2FA69C` (`GotoTime`), `0x573BA2B8` (`Play`), `0x4F15F91E` (`Pause`), `0x6444A519`, and `0x06875030`.
