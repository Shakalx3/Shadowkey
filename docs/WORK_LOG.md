# Shadowkey — Work Log

This file is the durable activity log for work performed on the Shadowkey repository.
Update it in the same repository after every meaningful investigation, source change,
build, release, or device test. Record facts and outcomes; distinguish completed work
from pending work and hypotheses.

## Working rules

- Before changing code, inspect the current repository state and the latest relevant log entry.
- Record the goal, files changed, reason for the change, and resulting commit SHA.
- Record GitHub Actions run IDs/URLs and the actual job conclusion; never call a queued or
  running build successful.
- Record release tag, asset filename, and direct download URL only after verifying the
  published release asset.
- Record device-test results separately from build results. A successful compile is not
  proof that the application works on a Nokia N95.
- Preserve known-good revisions and explicitly record any rollback or restoration.
- At the end of each work session, append current status, unresolved issues, and the next
  concrete action.

## 2026-12-08 — Restore coherent wolf mesh and begin texture rendering

### Known-good geometry restoration

- Restored `tools/export_native_viewer_mesh.py` from the earlier revision that produced
  coherent wolf geometry.
- Change commit: `ca2994e2e8c818fc196181df2448968c99ef2940`.
- Native ARMv5 SIS workflow:
  [run 48009514525](https://github.com/Shakalx3/Shadowkey/actions/runs/48009514525)
  completed successfully.
- User confirmed on the physical Nokia N95 that the wolf geometry is now correct.
- This is the current known-good geometry baseline. Do not replace its decoder casually.

### Textured renderer attempt (Step 166 work in progress)

- Modified `source_bundle/host/step165/main.cpp` to replace the wireframe draw path with
  a filled, depth-buffered triangle rasterizer.
- The implementation uses per-corner face UV coordinates, perspective-correct UV
  interpolation, RGB444-to-RGB565 conversion, and a transparent-colour check.
- Source commit: `1e12a86a88fb989da5506fc807bf6f69c57aa528`.
- GitHub Actions ARMv5 SIS workflow:
  [run 48037835309](https://github.com/Shakalx3/Shadowkey/actions/runs/48037835309).
- Last observed status: workflow was still in progress; toolchain download and mesh/texture
  export steps had completed, while ARMv5 configure/compile was still running.
- Build result: **not yet verified**.
- SIS publication: **not yet verified**.
- Nokia N95 texture result: **not yet tested**.

### Current project objective

Move from a single diagnostic wolf viewer to a loadable 3D scene in which the user can
walk around. The immediate prerequisite is to validate textured rendering on the N95.
After that, proceed incrementally with scene loading, camera controls, and player movement.

### Next actions

1. Recheck workflow 48037835309 and inspect compile output if it fails.
2. If successful, verify the release asset and record its exact download URL here.
3. Have the user test the SIS on the Nokia N95; record the observed texture and geometry result.
4. Only after texture validation, begin the next controlled feature step.

## 2026-12-08 — Step 166 texture-renderer build completed

- GitHub Actions run `48037835309` completed with conclusion **success**.
- Run URL: https://github.com/Shakalx3/Shadowkey/actions/runs/48037835309
- Published SIS asset verified:
  `Shadowkey3DViewer-48037835309.sis` (35,896 bytes).
- Release tag: `shadowkey-step165-sis-48037835309`.
- Direct download:
  https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-step165-sis-48037835309/Shadowkey3DViewer-48037835309.sis
- This confirms successful CI build and publication only. Textured rendering still requires validation on the physical Nokia N95.


## 2026-12-08 — Fix missing wolf rotation

- User confirmed that the texture appears correct, but the model does not rotate.
- Root cause found in the Step 166 renderer: yaw values and per-frame step constants existed,
  but the textured draw routine used hard-coded yaw values and the timer never advanced them.
- Updated `source_bundle/host/step165/main.cpp` so the renderer accepts the current yaw,
  advances it on each 150 ms timer tick, and applies a lightweight periodic normalization
  to limit floating-point drift.
- Source commit: `99deefbab7b2937b351fd25b35cb1bc4f217ab40`.
- ARMv5 SIS build: triggered by this commit; result and release asset pending verification.
- Nokia N95 rotation test: pending.
- Next: verify the GitHub Actions run, publish/verify the versioned SIS, then ask for device test.


## 2026-12-08 — Step 166 rotation fix built and SIS published

- Source commit: `99deefbab7b2937b351fd25b35cb1bc4f217ab40`.
- GitHub Actions run `48038731857` completed with conclusion **success**.
- Run URL: https://github.com/Shakalx3/Shadowkey/actions/runs/48038731857
- Both `build-e32` and `package-sis` jobs completed successfully, including ARMv5 compilation, S60 FP1 SIS creation, and release publication.
- Verified release tag: `shadowkey-step165-sis-48038731857`.
- Verified SIS asset: `Shadowkey3DViewer-48038731857.sis` (36,212 bytes).
- Direct download:
  https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-step165-sis-48038731857/Shadowkey3DViewer-48038731857.sis
- SHA-256: `d542f61e92d25c95aa34fd0a0a07df6903554a6e7fafea6fc3d80b96e2b5f8cc`.
- Build and publication are verified. Actual rotation on the physical Nokia N95 remains **untested**.
- Next: install this SIS on the N95 and confirm whether the wolf now rotates continuously while retaining the correct texture and geometry.


## 2026-12-08 — Switch diagnostic viewer from wolf to goblin NPC

- User confirmed the wolf now rotates on the physical Nokia N95; rotation is functional but not smooth.
- For a second independent extraction/rendering test, selected model slot `61`, `goblin.bin`, from the game's `models.txt`. This is a character/NPC model with a declared 128×128 texture, rather than another static prop.
- Updated `tools/export_native_viewer_mesh.py` to export only slot 61 and name it `goblin`; the same record parser, face indices, little-endian 8.8 UV extraction, RGB444 texture extraction, and generated native model-data format are reused.
- Updated `source_bundle/host/step165/main.cpp` comments to identify the single-model diagnostic as the goblin viewer. Rendering, depth buffering, UV interpolation, texture conversion, and timer rotation logic remain unchanged.
- Updated `.github/workflows/step165-native-3d-viewer.yml` labels and release notes for the NPC test.
- Commits:
  - exporter: `5227a25bf0384206d92e44cf8f176733775ab07a`
  - viewer source: `ac7104cc24865bf871f721d79f8eb291b0e2fc7f`
  - workflow: `9e43c4ef48843aa4c97e95af6b31498bb8478fad`
- The goblin record has not yet been validated by the exporter/CI; build and SIS publication are pending.
- Physical N95 test is pending. This test will establish whether the same extraction/rendering path works on a second, independently selected NPC asset.
- Next: verify the final workflow run, inspect its model manifest and build result, verify the versioned SIS release, then request the on-device visual check.


## 2026-12-08 — Goblin NPC viewer build and release published

- Workflow run `48040002786` completed successfully; both `build-e32` and `package-sis` jobs succeeded.
- NPC model export step completed successfully for selected slot 61 (`goblin.bin`).
- ARMv5 E32 compilation, S60 FP1 SIS creation, release publication, and workflow artifact publication all completed successfully.
- Verified release: https://github.com/Shakalx3/Shadowkey/releases/tag/shadowkey-step165-sis-48040002786
- Verified installer: `Shadowkey3DViewer-48040002786.sis`, 36,224 bytes.
- Direct download:
  https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-step165-sis-48040002786/Shadowkey3DViewer-48040002786.sis
- SHA-256: `06865421270fe007c4e21a22292cb26be8c222df6bbf7e6c764ba36839f761ec`.
- Export and build success do not establish that the model looks correct on the physical N95. Visual/texture correctness remains pending user device test.
- Next: install and inspect the goblin on the N95; if correct, investigate NPC skeletal/vertex animation resources and playback format.

## 2026-12-08 — Goblin embedded geometry animation prototype

- User confirmed the goblin model and texture render correctly on the physical Nokia N95; the extraction/UV/texture pipeline is now the validated baseline.
- Binary inspection of `models.idx` and `models.huge`: goblin slot 61 has 100 geometry frames and 128 vertices per frame (record offset 1,888,114; size 107,470 bytes). Wolf slot 68 has 70 geometry frames; zombie slot 69 has 157.
- The previous exporter parsed only the first XYZ frame and skipped the remaining frame blocks. No external skeleton file is needed for this first animation test: the candidate animation is embedded as sequential vertex poses in the model record.
- Exporter now writes all poses into a flattened vertex array and records frame count in `TModelData`.
- Viewer now selects successive pose blocks on its existing 150 ms timer while preserving the validated face/UV/texture pipeline and yaw rotation.
- Playback currently advances one source pose per 150 ms tick (~6.7 FPS); source timing and whether all 100 frames form a single loop remain unverified. Device test is required.
- Commits: exporter `3b89a70f58b2f809578c544684e8b6dedd3a3118`; viewer `1fb07e11889d96c48f8cae912da1616d99fba357`.
- Build/release status: pending.


## 2026-12-08 — Goblin embedded-pose animation prototype built

- Viewer source commit: `1fb07e11889d96c48f8cae912da1616d99fba357`.
- Exporter commit: `3b89a70f58b2f809578c544684e8b6dedd3a3118`.
- The exporter now preserves all 100 geometry pose blocks for goblin slot 61 (128 vertices per pose); the viewer advances through those poses on its 150 ms timer while retaining the validated textured triangle renderer and yaw rotation.
- GitHub Actions run `48041319289` completed with conclusion **success**. Both `build-e32` and `package-sis` jobs succeeded.
- Verified release: https://github.com/Shakalx3/Shadowkey/releases/tag/shadowkey-step165-sis-48041319289
- Verified installer: `Shadowkey3DViewer-48041319289.sis` (85,088 bytes).
- Direct download: https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-step165-sis-48041319289/Shadowkey3DViewer-48041319289.sis
- SHA-256: `6303caea4d8b2833ebda848562ef82b4ba9ba3fe5f75562a152187498e13a73c`.
- Build and publication are verified. The on-device animation result is **not yet tested**. The assumed single 100-pose loop and 150 ms source timing remain hypotheses.
- Next: install on the Nokia N95 and inspect whether the goblin visibly animates correctly, whether the sequence loops cleanly, and whether playback speed is acceptable. Then determine whether the 100 poses contain one clip or multiple clips and identify their timing.
