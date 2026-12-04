# Turn 10 `MLPDataStart` Circuit Track AI & Pit-Lane Format (`FORMAT-MLP-TRACK-AI`)

> Clean-room specification for FM3/FM4 `Media/AI/Tracks/*.geo`, `*.irt`, `*.seg`, and `*.pit` files (`RE-10`, `ARCH-21`).

## 1. Self-Describing Envelope

Every `.geo`, `.irt`, `.seg`, and `.pit` file begins with an ASCII header starting with `MLPDataStart:\n`, followed by one newline-terminated field descriptor per binary array:

```text
<field_name>:<type>:<rows>:<cols>:<byte_offset>
```

- Supported `<type>` tokens: `char`, `int8`, `uint8`, `int16`, `uint16`, `int32`/`int`, `uint32`/`uint`, `float`, `double`.
- Xbox 360 FM3 files store binary payloads in **big-endian** starting at the lowest declared `<byte_offset>`.
- Total element count per field is `rows * cols`. Matrix splines (`pitin`, `pitout`, `pitparkin1..12`, etc.) store `rows = 3` (X, Y, Z planar rows) by `cols = N` points.

## 2. File Schemas

- **`.geo` (Track Ribbon Geometry & Optimal Line):**
  - `iCRC:uint32[6x1]`, `iLength:int32[1x1]`, `iType:int8[1x1]`
  - `fWaypointX/Y/Z:float[Nx1]` — track centerline in world metres
  - `fNormalX/Y/Z:float[Nx1]` — road surface normal per waypoint
  - `fLeftWallChi`, `fRightWallChi:float[Nx1]` — signed lateral wall distances from centerline (metres)
  - `fChiOptimal:float[Nx1]` — optimal racing line lateral offset (metres)
  - `fLeftCurbChi`, `fRightCurbChi:float[Nx1]` — curb edge lateral offsets (metres)
- **`.seg` (Corner / Sector Segmentation):**
  - `iNumSegments`, `iTrackLength`, `iStart[Sx1]`, `iApex[Sx1]`, `iEnd[Sx1]`, `iLength[Sx1]`, `fPeakCurvature[Sx1]`, `iTurnType[Sx1]`
- **`.pit` (Pit-Lane Entry/Exit & Pit Box Splines):**
  - `TrackName:char[1xK]`, `TrackData:int[1x4]`
  - `pitentrancespline`, `pitexitspline`, `pitin`, `pitout`, `pitabort` (`float[3xN]`)
  - `pitparkin1..12`, `pitparkout1..12` (`float[3xN]`, empty `3x0` for unused stalls)
- **`.irt` (Multi-Column Ideal Racing Trajectories):**
  - `trackName:char`, `m_iLastWrittenSegment`, `m_iLastWrittenColumn`, `m_iColumns`, `line_int_K`, `line_float_K`

## 3. Mapping to `IRacingLineProvider` (`libs/race/include/race/racing_line_provider.h`)

- `MlpRacingLineProvider` converts `.geo` waypoints + surface normals + wall/optimal offsets into canonical `AiLineFile` (`x, y, z`, left lateral vector scaled by `half_width`, normalized `offset = chi_opt / half_width`) so `RaceLine`, `RibbonGround`, AI drivers, and 3D Driving Line work identically across open-world `.owt` and circuit `MLPDataStart` tracks.
- Verified on **305 / 305** FM3 Disc 1 `.geo`/`.irt`/`.seg`/`.pit` files across 80 ribbons (`0` failures).
