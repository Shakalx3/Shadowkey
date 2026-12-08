# Crypt3 grid reconstruction checkpoint — 2026-12-08

## Confirmed decoded structures

The Crypt3 resources share the same 4-byte little-endian decoded-size prefix followed by a zlib stream.

### Crypt3.zmp

- Decoded payload: 98,436 bytes.
- Bytes 0–31, 32–63 and 64–95 contain the strings `Crypt3`, `No Auth` and `Nondescript`.
- At offset 128, two little-endian 16-bit values are 128 and 128.
- The remaining 98,304 bytes divide exactly into 128 × 128 cells of 6 bytes each.
- Each cell is currently decoded as three little-endian 16-bit fields. Their precise engine semantics are not yet established.

### Crypt3.zcp

- Decoded payload: 9,724 bytes.
- The first 16-bit value is 270.
- The remaining bytes divide exactly into 270 records of 36 bytes.
- The third 16-bit field of every grid cell is in the range 0–269, and all 270 values occur in the grid. This strongly suggests a relationship between grid cells and the 270-record table, but the per-record geometry/material layout is still being reverse engineered.

### Grid/path correlation

- The first grid field has 3,135 zero-valued cells.
- All 23 points in `Crypt3.pth` land on cells where the first field is zero.
- The path coordinates use the same 0–127 grid coordinate space as the decoded map.
- This is strong evidence that field zero marks the pathable/floor region, but it is not yet a complete collision specification.
- The 129 entity placements have 103 records on zero-valued cells; the remaining placements include props and creatures that can legitimately occupy special/non-floor cells. Entity positions therefore are not used to redefine the walkability mask.

The inspection workflow is:
https://github.com/Shakalx3/Shadowkey/actions/runs/48047013086

It successfully exported:
- `Crypt3_grid_field0.bmp`
- `Crypt3_grid_field1.bmp`
- `Crypt3_grid_tile_ids.bmp`
- `Crypt3_grid_entities.bmp`
- `Crypt3_grid_analysis.json`

## First-person prototype — Step166

A separate native S60 application has been added under `source_bundle/host/step166`.

- Uses a 128 × 128 walkability mask generated from cells whose first field is zero.
- Uses a first-person DDA raycaster rather than the triangle rasterizer. This is a deliberate performance choice for the N95.
- Builds static wall columns around blocked grid cells.
- Uses a provisional 64 × 64 RGB565 crop from the Crypt3 indexed stone atlas.
- Arrow keys move and turn; Escape/Backspace exits.
- Starts in the eastern chamber near the first UmbraKeth path point.

### Known limitations of this first pass

- It is a grid-based reconstruction, not yet the original polygonal room mesh.
- Vertical height from the second cell field is not yet decoded.
- The 270 `.zcp` records are not yet interpreted as geometry/material definitions.
- The 64 × 64 wall texture crop is provisional; exact per-cell atlas UV/material selection remains future work.
- The 20 FPS target has not been measured on the physical N95. The timer is configured for 30 updates per second, but actual frame rate depends on device performance.

Build workflow:
https://github.com/Shakalx3/Shadowkey/actions/workflows/step166-crypt3-first-person.yml


## Step166 build result — 2026-12-08

The native ARMv5 build and S60 FP1 SIS packaging both completed successfully.

- GitHub Actions run: https://github.com/Shakalx3/Shadowkey/actions/runs/48047836919
- E32 image: 68,312 bytes; UID3 validation passed (`0xE000BEF2`).
- SIS: 33,188 bytes; recognized by the host `file` utility as a Symbian OS 9.x installation file.
- SHA-256: `932621da8a5f93f56559dbb01603c3a04b087c9ccaf9527f08b8b0a81c895785`
- Release: https://github.com/Shakalx3/Shadowkey/releases/tag/shadowkey-step166-sis-48047836919
- Direct SIS: https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-step166-sis-48047836919/ShadowkeyCrypt3Explorer-48047836919.sis

The SIS was downloaded from the workflow artifact and its SHA-256 and file type were independently checked against the build log. It has not yet been installed or tested on the physical Nokia N95; frame rate, key handling and collision behavior still require device testing.


## Second dungeon candidate and shared-exporter probe — 2026-12-08

A first resource-size comparison identified **Crypt2** as the next practical compatibility test:

| Zone | .zmp stored bytes | .zcp stored bytes | .pth bytes | Route points |
|---|---:|---:|---:|---:|
| Crypt2 | 23,324 | 1,710 | 318 | 31 |
| Crypt1 | 34,019 | 4,730 | 326 | 32 |
| broken1 | 25,469 | 1,915 | 2 | none |
| broken2 | 18,671 | 959 | 2 | none |

All inspected .zmp files declare the same 98,436-byte decoded payload, corresponding to the same 128x128 grid layout. The smaller stored .zcp in Crypt2 makes it a promising compact test, but compressed file size is not a direct measure of dungeon footprint or playtime. Crypt2 has a non-empty 31-point .pth, making it easier to validate navigation than broken1/broken2, whose .pth files are empty.

The native exporter has now been generalized to accept a zone basename (`--map Crypt2`) rather than hard-coding Crypt3. The Step166 workflow continues building the Crypt3 phone test, and additionally exports Crypt2 into a temporary header as a compatibility check. This validates the shared grid/atlas assumptions without yet switching the on-device starting map. The actual Crypt2 walkability, spawn point, orientation, and texture atlas appearance still need inspection before making it the next playable test.
