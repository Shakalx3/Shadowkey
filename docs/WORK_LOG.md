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


## 2026-12-09 — EGL/GLES startup isolation: Steps 169–172

### Step 169 — known-good GDI control restored under a fresh UID

- Built a near-exact copy of the working Step166/Step166-style Window Server + GDI application under UID3 `0xE000BEF5`.
- Source: `source_bundle/host/step169/`; workflow: `.github/workflows/step169-gdi-control.yml`.
- GitHub Actions run `48235835858` completed successfully:
  https://github.com/Shakalx3/Shadowkey/actions/runs/48235835858
- Verified release:
  https://github.com/Shakalx3/Shadowkey/releases/tag/shadowkey-step169-sis-48235835858
- Direct SIS:
  https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-step169-sis-48235835858/ShadowkeyStep169GDI-48235835858.sis
- Physical Nokia N95 result: user confirmed the app works; buttons respond and the display changes.
- This is a validated fresh-UID GDI baseline.

### Step 170 — EGL/GLES imports linked but never invoked

- Copied the Step169 GDI runtime and retained EGL/GLES import references without calling graphics APIs.
- Purpose: determine whether linking/importing EGL/GLES alone prevents application startup.
- Source: `source_bundle/host/step170/`; workflow: `.github/workflows/step170-import-control.yml`.
- GitHub Actions run `48236446082` completed successfully:
  https://github.com/Shakalx3/Shadowkey/actions/runs/48236446082
- Verified release:
  https://github.com/Shakalx3/Shadowkey/releases/tag/shadowkey-step170-sis-48236446082
- Direct SIS:
  https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-step170-sis-48236446082/ShadowkeyStep170ImportControl-48236446082.sis
- Physical Nokia N95 result: user confirmed it works.
- Conclusion: the EGL/GLES imports and link dependencies alone do not explain the blank application.

### Step 171 — call eglGetDisplay during startup

- Added one runtime EGL call, `eglGetDisplay(EGL_DEFAULT_DISPLAY)`, and attempted to report whether a display handle was returned using the GDI interface.
- Source: `source_bundle/host/step171/`; workflow: `.github/workflows/step171-get-display.yml`.
- GitHub Actions run `48236968763` completed successfully:
  https://github.com/Shakalx3/Shadowkey/actions/runs/48236968763
- Verified release:
  https://github.com/Shakalx3/Shadowkey/releases/tag/shadowkey-step171-sis-48236968763
- Direct SIS:
  https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-step171-sis-48236968763/ShadowkeyStep171GetDisplay-48236968763.sis
- Physical Nokia N95 result: user reports that the icon is present but launching the application does not produce a working screen.
- Interpretation: this startup-time test failed on device. It does not yet prove whether the EGL call itself is the cause, because the call occurs before the GDI window is shown.

### Step 172 — defer eglGetDisplay until after the GDI UI is visible

- Created a follow-up isolation test using the proven Step169 GDI window/event loop.
- The intended flow is to display the GDI interface first, then call `eglGetDisplay(EGL_DEFAULT_DISPLAY)` only after the user presses the center key. The result is displayed as `EGL GET DISPLAY: OK` or `EGL GET DISPLAY: NO DISPLAY`.
- No EGL initialization, config selection, surface/context creation, or GLES drawing is performed.
- Source: `source_bundle/host/step172/`; workflow: `.github/workflows/step172-deferred-get-display.yml`.
- Source commits:
  - app: `254da0281be83bd97c5e5860713600a3ecc02bd6`
  - header: `59df3fd9d695d0dc281e05f00b24445ffea3f02f`
  - model: `6de39242cad2df5bcdbeeadbbe3abb59ae0d0f0e`
  - window server: `ee794cfcd52475ae72575b24cfdae63779ee93fd`
  - CMake: `e9c347f9a41e06bb7a41dcbbdae1bb4292a1c411`
  - registration resource: `6cb44a9cd79bb8741e35d593a3633d30b01be0b2`
  - workflow correction: `77083ba2a2bf8a61246a3f68fd849cfc2bdc3a49`
- GitHub Actions run `48237823575` completed successfully; both `build-e32` and `package-sis` jobs succeeded:
  https://github.com/Shakalx3/Shadowkey/actions/runs/48237823575
- Verified release:
  https://github.com/Shakalx3/Shadowkey/releases/tag/shadowkey-step172-sis-48237823575
- Verified SIS: `ShadowkeyStep172DeferredGetDisplay-48237823575.sis`, 27,300 bytes.
- Direct download:
  https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-step172-sis-48237823575/ShadowkeyStep172DeferredGetDisplay-48237823575.sis
- SHA-256: `d8b54acaf644221282e563a3f5699a177adb35df0cabf8ec4eec2c5459ef5caa`.
- Device test: **pending**. A successful CI build is not evidence that the app works on the N95.

### Current EGL/GLES investigation status

- Confirmed on-device: Step169 GDI-only application works.
- Confirmed on-device: Step170 works with EGL/GLES imports linked but unused.
- Reported on-device failure: Step171, which invokes `eglGetDisplay` before showing the GDI interface.
- Pending: Step172, which defers that single call until after the GDI UI is displayed and the center key is pressed.
- Next action: obtain the Step172 physical-device result. If the GDI interface appears, ask the user to press the center key once and report whether the status changes to `OK`, `NO DISPLAY`, or the app becomes unresponsive. Do not proceed to `eglInitialize` until this result is known.


### Step 172 — physical device retest: application still does not launch

- User tested the published Step172 SIS on the Nokia N95.
- Result: the application icon is present, but it is inactive and the application does not start. No GDI interface is shown.
- This result is distinct from a visible interface freezing after the center-key EGL test: the UI never becomes visible.
- The intended deferred EGL call is located in the center-key event handler, after `gStep172FirstDrawDone` becomes true. Therefore the device result does not establish that the `eglGetDisplay` call itself was executed.
- Current conclusion: Step172 fails before the planned runtime EGL test can be observed. The successful CI build/package is not evidence of runtime launch.
- Next investigation: compare the Step172 E32/SIS package and generated import/startup code against known-good Step169 and Step170. Pay particular attention to E32 imports, executable metadata, UID/registration resources, and any code emitted for the deferred EGL call. Do not proceed to `eglInitialize`.


## 2026-12-09 — Corrected EGL import diagnosis and Step173 isolation test

### Binary comparison of known-good and failed builds

- Downloaded and inspected the actual GitHub Actions artifacts for Steps 169, 170, and 172, rather than relying on source declarations or CMake link lines.
- Step169 E32: 41,112 bytes; no `libegl.dll` import and no `eglGetDisplay` relocation/string.
- Step170 E32: 41,112 bytes; also no `libegl.dll` import and no `eglGetDisplay` relocation/string. The Step170 source's global function-pointer probes were removed by optimization/link-time section garbage collection. Thus Step170 did **not** test whether the device can resolve EGL imports. This corrects the earlier Step170 conclusion in this log.
- Step172 E32: 41,680 bytes; contains the `eglGetDisplay` reference and a real `libegl.dll` import entry. Its SIS package contains the expected app EXE and registration RSC paths; no obvious filename/UID mismatch was found in the generated PKG.
- Device result for Step172: application icon is present but the app does not become active; no GDI interface appears. Since the EGL call is deferred until a center-key event after the first draw, the failure occurs before the intended EGL call can be observed.
- Current leading hypothesis: EKA2 loader cannot resolve the new `libegl.dll` import on this firmware, or the import ABI/ordinal is incompatible. This remains a hypothesis until the import-only control is tested on the physical phone.

### Step173 — forced EGL import, no EGL call

- Created a copy of the known-good Step169 GDI application with a single real relocation against `eglGetDisplay`.
- The app reads a volatile function pointer to force the linker to retain the import, but never calls the EGL function. The GDI window/event loop remains the Step169 baseline.
- CMake links WindowServer, GDI, and EGL only; GLES is not linked for this test.
- Source: `source_bundle/host/step173/`; workflow: `.github/workflows/step173-egl-import-only.yml`.
- Key commits:
  - app import probe: `5e83fce712332aeb52ea90083096e10395f6d740` (follow-up compile-safety correction: `5cfc8d89d6dc94510d8446ed203b13757bc8fdb8`)
  - workflow: `fa5ebc8f3f2d94b9ffcafd4162772a51f77635b0` (trigger/description correction: `1e2e63a1b48222a08c54f3da068486ab8b6bb874`)
- Workflow run `48238997907` was observed in progress at the time of this log update:
  https://github.com/Shakalx3/Shadowkey/actions/runs/48238997907
- Build/release/device status: pending. Do not treat the run as successful until both jobs finish and the SIS asset is verified.
- Interpretation plan:
  - If Step173 fails to launch like Step172, the EGL DLL import/ABI is the primary suspect; the next task is to verify the correct N95 system DLL name and ordinal map.
  - If Step173 launches and GDI works, the import can be resolved and the runtime call `eglGetDisplay` is the likely fault.


### Step173 build-system corrections

- First Step173 compile attempt failed because the probe used an undeclared Symbian error constant; this was corrected.
- The next E32 conversion rejected a pointer-only import as an unreferenced dynamic symbol/proxy. This confirms that merely taking the function address is not sufficient for this toolchain's E32 converter.
- Updated the probe to retain a conditional call behind a volatile gate initialized to false and never modified. The linker must retain the real `eglGetDisplay` relocation, while normal application execution never enters the branch and therefore does not call EGL.
- The corrected source commit is `9a848ae43fc0c43823dd9651779d41fca0a9ad45`.
- Corrected workflow run `48239209326` was queued at the time of this note:
  https://github.com/Shakalx3/Shadowkey/actions/runs/48239209326
- Earlier failed attempts are recorded in Actions runs `48238997907` and `48239023915`; neither produced a SIS and neither was device-tested.


### Step173 — build and binary verification completed

- Corrected workflow run `48239209326` completed successfully; both ARMv5 E32 build and Windows SIS packaging/publication jobs succeeded:
  https://github.com/Shakalx3/Shadowkey/actions/runs/48239209326
- Verified release:
  https://github.com/Shakalx3/Shadowkey/releases/tag/shadowkey-step173-sis-48239209326
- Verified SIS: `ShadowkeyStep173EGLImportOnly-48239209326.sis`, 27,092 bytes.
- Direct download:
  https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-step173-sis-48239209326/ShadowkeyStep173EGLImportOnly-48239209326.sis
- SHA-256: `88ad8deaa7c174b45e537480345c3c1386c96fa6a41d1b83e2df916cb25505ac`.
- Downloaded and inspected the workflow artifact's E32 executable: 41,292 bytes, UID3 `0xE000BEF9`; the binary contains `libegl.dll` and `eglGetDisplay`, but no `libglesv1_cm.dll` import. The package installs only the app executable and registration resource, so it does not bundle a copy of the EGL DLL.
- Device test: **pending**. This is the first clean test of whether a real `libegl.dll` import alone prevents the known-good GDI application from launching. User should not press any button expecting EGL behavior; the conditional EGL branch is permanently false in this test build.


### Step173 — physical N95 test failed; correct S60 graphics DLL identified

- User tested the verified Step173 SIS on the Nokia N95 RM-320: application icon is present, but the app does not launch/show its GDI UI.
- Since Step173 contains a real `libegl.dll` import but never calls EGL, the device failure is at or before loader resolution of that import (or another E32 import-table issue), not an EGL API call or GLES rendering path.
- Inspected the modern toolchain source: its generic `Symbian::EGL` target maps to `libegl.dll`, and `Symbian::GLES1` maps to `libglesv1_cm.dll`. This is not the S60 3rd Edition FP1 OpenGL ES 1.1 contract.
- Historical S60 documentation for the 3rd Edition FP1 SDK identifies `libgles_cm.lib` as the combined OpenGL ES 1.1 + EGL import library. A binary reconstruction of a Nokia 5320 ROM identifies the corresponding runtime module as `libgles_cm.dll`, UID3 `0x101FCABD`, and reads `eglGetDisplay` at ordinal 14. The 5320 is not the user's N95, so the ordinal is a strong candidate, not yet independently proven against RM-320 v35.
- External references: https://www.cnblogs.com/SunWentao/archive/2008/09/19/1294231.html and https://binarybacktrace.com/symbian-bible (graphics path, lines 1639–1656).
- Corrective test Step174 is designed to import `eglGetDisplay` ordinal 14 from `libgles_cm.dll` only, without calling it, while retaining the proven Step169 GDI UI. It uses a custom import proxy so the E32 import block names the actual combined S60 GLES DLL rather than the generic `libegl.dll` / `libglesv1_cm.dll` pair.
- Step174 sources: `source_bundle/host/step174/`; workflow: `.github/workflows/step174-gles-import-only.yml`.
- Source commits include `77cee7662ea419543d0fac310c6211f998ceec6b` (probe), `6c1531a1dc37734e8f2f523596649284c8a5b378` (CMake), and `0efce6e856833568a286059a7695f25388c14b73` (workflow correction).
- Latest corrected workflow run `48240389497` was queued/in progress at the time of this note: https://github.com/Shakalx3/Shadowkey/actions/runs/48240389497. Build/release/device status pending.


### Step174 — correct combined S60 GLES import package published

- The first Step174 workflow revision failed because a temporary proxy-generation step passed an incorrectly quoted linker version-script path. This was removed; the proxy is now generated directly by the project's CMake subdirectory.
- Corrected workflow run `48240531682` completed successfully; both E32 build and SIS packaging/publication succeeded:
  https://github.com/Shakalx3/Shadowkey/actions/runs/48240531682
- Verified release:
  https://github.com/Shakalx3/Shadowkey/releases/tag/shadowkey-step174-sis-48240531682
- Verified SIS: `ShadowkeyStep174GLESImportOnly-48240531682.sis`, 27,088 bytes.
- Direct download:
  https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-step174-sis-48240531682/ShadowkeyStep174GLESImportOnly-48240531682.sis
- SHA-256: `0563578e3d06d6faf1afa1ab125149b4b18f5cf84e24d9ca0a937b1f9648b2d3`.
- Downloaded and inspected workflow artifact E32: 41,304 bytes, UID3 `0xE000BEFA`; it imports `libgles_cm.dll` and contains the `eglGetDisplay` import symbol. It does not import `libegl.dll` or `libglesv1_cm.dll`.
- The custom import proxy exports only `eglGetDisplay` at ordinal 14, based on the reconstructed Nokia 5320 libgles_cm ROM export table. This is a loader-only probe; the EGL call is guarded by a volatile false value and is never executed. The exact ordinal should still be independently confirmed against the user's RM-320 v35 firmware before any call is made.
- Device test: pending. The user should install and launch Step174 only; if the known GDI UI appears, that demonstrates the N95 can resolve the combined `libgles_cm.dll` import and strongly confirms the earlier DLL-name mismatch.

## 2026-12-09 — Step175 deferred eglGetDisplay runtime test published

- User confirmed Step174 launches on the physical Nokia N95 and displays the GDI cross/center control interface. This validates that the device resolves the libgles_cm.dll import-only test.
- Step175 preserves the Step174 GDI window/event loop and performs exactly one EGL operation only after the user presses the center key: eglGetDisplay(EGL_DEFAULT_DISPLAY).
- The center square then changes color: green means a non-EGL_NO_DISPLAY handle was returned; red means EGL returned EGL_NO_DISPLAY. No eglInitialize, config selection, surface/context creation, or GLES drawing is attempted yet.
- The import proxy is generated with the Symbian platform SDK's validated ARM soft-float ordinal-proxy generator from a one-symbol DEF entry (eglGetDisplay @ 14 NONAME) targeting libgles_cm.dll. The ordinal remains based on the reconstructed Nokia 5320 export table; exact RM-320 v35 ordinal confirmation is still pending.
- Build corrections:
  - Initial workflow attempt failed because the hand-written proxy CMake target duplicated its object-library target.
  - Second attempt generated a hand-written ELF proxy that the E32 converter rejected as not being a generated ARM soft-float ordinal proxy.
  - Replaced it with the SDK's build_import_proxy generator, then restored ASM language in the app project so the E32 startup object and _E32Startup entry are linked.
- Final source commit: dafcaef2545bf7a282fd835db3dd312fb07d7724.
- GitHub Actions run 48248378780 completed successfully; both build-e32 and package-sis jobs succeeded:
  https://github.com/Shakalx3/Shadowkey/actions/runs/48248378780
- Verified release:
  https://github.com/Shakalx3/Shadowkey/releases/tag/shadowkey-step175-sis-48248378780
- Verified SIS: ShadowkeyStep175EGLGetDisplay-48248378780.sis, 27,064 bytes.
- Direct download:
  https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-step175-sis-48248378780/ShadowkeyStep175EGLGetDisplay-48248378780.sis
- SHA-256: f06dfac7a551f137280d101585c64f97dac890d56d70d6e8b1074ce4ee539311.
- Downloaded and inspected the final workflow artifact: E32 image is 41,292 bytes; it contains libgles_cm.dll and eglGetDisplay, and does not contain libegl.dll. The SIS artifact is present and matches the published asset size.
- Physical N95 test of Step175 is pending. Install and launch the app; after the GDI interface appears, press the center key once. Report whether the center square turns green, red, or the application hangs/closes. Do not press repeatedly.

## 2026-12-09 — Step175 SIS packaging correction (replacement release)

- User reported that the first Step175 SIS (run 48248378780) was rejected by the N95 as corrupt and would not install.
- Compared the first Step175 package with the known-installing Step174 package. The Step175 PKG destination paths had doubled backslashes, unlike Step174. This was the packaging defect; the first SIS must not be used.
- A first attempted path correction (run 48252221665) still left doubled separators before the filenames. Artifact inspection caught this before recommending that package; do not use that release either.
- Replaced the two PKG destination lines completely with the exact single-separator paths matching Step174:
  - !:\sys\bin\ShadowkeyStep175EGLGetDisplay.exe
  - !:\private\10003a3f\import\apps\ShadowkeyStep175EGLGetDisplay_reg.rsc
- Final corrected source/workflow commit: 03165e6863f31bafd8621053cc551bd2af33cc10.
- Final GitHub Actions run 48252508372 completed successfully; build-e32 and package-sis both succeeded:
  https://github.com/Shakalx3/Shadowkey/actions/runs/48252508372
- Final release: https://github.com/Shakalx3/Shadowkey/releases/tag/shadowkey-step175-sis-48252508372
- Final SIS: ShadowkeyStep175EGLGetDisplay-48252508372.sis, 27,064 bytes.
- Direct download: https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-step175-sis-48252508372/ShadowkeyStep175EGLGetDisplay-48252508372.sis
- SHA-256: 3a476ffbb63b84cad0e28e4040df1a5656a606308e5c96981487d08ff160ae9c.
- Downloaded the final workflow artifact and inspected the actual PKG text: both destination paths now contain exactly one backslash at every path separator, matching Step174. Final SIS is present and matches the published asset size and SHA-256.
- Physical installation on the user's N95 remains pending; successful CI packaging and PKG inspection do not substitute for device installation testing.


## 2026-12-09 — Step176 deferred eglInitialize test published

- User confirmed the corrected Step175 test displays a green center square after pressing the center key. This establishes that `eglGetDisplay(EGL_DEFAULT_DISPLAY)` returned a non-`EGL_NO_DISPLAY` handle on the user's Nokia N95 RM-320.
- Step176 is based on the working Step175 GDI window/event loop. On the first center-key press it calls `eglGetDisplay(EGL_DEFAULT_DISPLAY)`, then calls `eglInitialize(display, &major, &minor)` only if a display handle was returned.
- Result display: green center square means `eglInitialize` returned `EGL_TRUE`; red means display acquisition or initialization failed. The test does not yet select an EGL config, create a window surface/context, or issue GLES drawing calls.
- Import proxy includes `eglGetDisplay @ 14` and `eglInitialize @ 17` from the combined `libgles_cm.dll`. The latter ordinal is still inferred from the reconstructed Nokia 5320 export table and must be treated as a device-test hypothesis until this test runs on the user's RM-320.
- Source: `source_bundle/host/step176/`; workflow: `.github/workflows/step176-egl-initialize.yml`.
- Build corrections:
  - Initial run `48254207735` failed because the workflow passed `STEP176_PROXY` while CMake still checked `STEP175_PROXY`.
  - Run `48254434566` built the E32 successfully but SIS packaging stopped because the workflow referenced the old registration-resource filename. A subsequent run also encountered a transient GitHub release API rate limit.
  - Corrected the proxy variable and registration-resource path, then retried with run `48254885931`.
- Final GitHub Actions run `48254885931` completed successfully; both ARMv5 E32 build and Windows SIS packaging/publication jobs succeeded:
  https://github.com/Shakalx3/Shadowkey/actions/runs/48254885931
- Verified release:
  https://github.com/Shakalx3/Shadowkey/releases/tag/shadowkey-step176-sis-48254885931
- Verified SIS: `ShadowkeyStep176EGLGetDisplay-48254885931.sis`, 27,120 bytes.
- Direct download:
  https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-step176-sis-48254885931/ShadowkeyStep176EGLGetDisplay-48254885931.sis
- SHA-256: `0ff721300140f9562164ddf73cee866b2c5f860a86ab263774581fadc3034946`.
- Downloaded and inspected the final workflow artifact: the SIS digest matches the published release metadata; the E32 executable is 41,396 bytes with UID3 `0xE000BEFC`; the PKG contains the same single-backslash installation destinations as the known-working Step174/Step175 packages.
- Physical N95 test of Step176: pending. Install and launch the app; after the GDI interface appears, press the center key once. Report whether the center square turns green, red, or the application hangs/closes. Do not press repeatedly.


## Step176 device result — confirmed on Nokia N95 RM-320

- User installed and launched Step176 successfully and reported **green** after pressing the center key.
- This confirms on the user's actual RM-320 / firmware 35.0.001 that the `eglGetDisplay(EGL_DEFAULT_DISPLAY)` + `eglInitialize(display, &major, &minor)` sequence succeeds through the `libgles_cm.dll` import proxy.
- The combined DLL import and the tested ordinals `eglGetDisplay @ 14` and `eglInitialize @ 17` are therefore confirmed for this device/firmware.
- Next controlled test: keep the known-working GDI interface as fallback, then add EGL config selection and window-surface/context creation as separate observable stages. Do not start full animated GLES rendering until surface/context creation is verified.



## 2026-12-09 — Step177 EGL config/window surface/context diagnostic

- Added a new test app under `source_bundle/host/step177/`, preserving the known-working Step176 Window Server + GDI event loop and directional controls.
- A single center-key press runs the EGL stages in order: `eglGetDisplay`, `eglInitialize`, `eglChooseConfig`, `eglCreateWindowSurface` using the existing Symbian `RWindow`, `eglCreateContext`, and `eglMakeCurrent`.
- Center-square result: red = display/init failure; orange = no EGL config; yellow = window-surface creation failure; blue = context creation failure; green = `eglMakeCurrent` succeeded. The test deliberately does not issue GLES drawing calls.
- New UID3: `0xE000BEFD`; combined DLL: `libgles_cm.dll`. Import ordinals 14 and 17 were physically confirmed by Step176. Candidate ordinals 1, 3, 6, and 18 remain hypotheses pending this Step177 device test.
- The window-surface call passes the address of the live Symbian `RWindow` as `EGLNativeWindowType`; this is the critical native-window integration assumption being tested.
- Added workflow `.github/workflows/step177-egl-surface-context.yml`. Corrected generated target, executable, registration resource and SIS filenames before allowing the workflow to run.
- Source/workflow commits: initial Step177 files `f4ad8b368813af1cb37f8d85865befa5669db5ae` through `ca8ad5804cff227c579a2dbfa039b8145159ae07`.
- First CI attempt exposed duplicate DEF ordinals in the generated import list; corrected the workflow. The next attempt hit a transient GitHub API rate limit while downloading the toolchain asset; rerunning the failed build job succeeded.
- Final GitHub Actions run `48267978649` completed with conclusion **success**; both `build-e32` and `package-sis` jobs succeeded:
  https://github.com/Shakalx3/Shadowkey/actions/runs/48267978649
- Verified release: https://github.com/Shakalx3/Shadowkey/releases/tag/shadowkey-step177-sis-48267978649
- Verified SIS asset: `ShadowkeyStep177EGLSurfaceContext-48267978649.sis`, 27,408 bytes.
- Direct download: https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-step177-sis-48267978649/ShadowkeyStep177EGLSurfaceContext-48267978649.sis
- SHA-256: `497a4c4d93b11cfcc5c4aa53739adafbf045dcccddaf81d927bccd17154a2131`; matches both the packaging job log and GitHub release asset digest.
- Build and SIS publication are verified. Physical Nokia N95 test remains **pending**; the import ordinals for config/surface/context/make-current and the native `RWindow` handle assumption are not yet confirmed on the device.
- Next: install this SIS on the RM-320, launch, press the center key once, and report the center square color.

## 2026-12-09 — Step178 device result and Step179 build investigation

### Step178 — EGL config selection confirmed on device

- User tested Step178 on the Nokia N95 RM-320 and confirmed that pressing the center key turns the center square green.
- Step178 executes the previously confirmed eglGetDisplay + eglInitialize sequence, then eglChooseConfig.
- This is evidence that EGL config selection returned at least one matching config on the physical device. It does not yet establish that a native window surface or EGL context can be created.
- Retain Step178 as the known-good diagnostic baseline.

### Step179 — surface/context diagnostic: first CI attempt failed before SIS packaging

- Inspected the latest main commit and Step179 source/workflow after the Step178 device result.
- Step179 source is under source_bundle/host/step179/; workflow is .github/workflows/step179-egl-surface-context.yml.
- Intended test sequence: eglGetDisplay, eglInitialize, eglChooseConfig, eglCreateWindowSurface using the live Symbian RWindow, eglCreateContext, and eglMakeCurrent. No GLES drawing is attempted yet.
- GitHub Actions run 48277742588: https://github.com/Shakalx3/Shadowkey/actions/runs/48277742588
- The ARMv5 E32 compile and link completed, but the workflow failed in its post-build E32 validation step. The executable generated UID3 0xE000BEFD, while the workflow expected 0xE000BEFF.
- Root cause: Step179 CMake currently declares UID3 0xE000BEFD, reusing the Step177 UID, while the Step179 workflow validation expects 0xE000BEFF. This is a source/workflow metadata mismatch, not a C++ compilation failure.
- The E32 publication step was skipped; the Windows SIS packaging job was also skipped. No Step179 SIS was produced or published. Do not ask the user to install a Step179 package from this failed run.
- The current Step179 source combines all remaining EGL stages into one center-key action. Before device testing, keep the known-good GDI UI and ensure the result color uniquely identifies the first failing stage.
- Next action: correct the UID3 mismatch consistently (use a fresh UID not used by Step177/178), inspect the EGL import ordinals against the confirmed S60 FP1 combined libgles_cm.dll contract, rerun CI, and verify both E32 and SIS artifacts before requesting a device test.

### Work-log requirement

- Continue updating this docs/WORK_LOG.md file for every meaningful source investigation/change, build attempt, release, and physical-device result. Keep failed attempts and their causes; never describe a failed or unverified build as complete.
## 2026-12-09 — Step179 UID and EGL result-indicator corrections

- Continued the Step179 repair after reviewing the failed run and all relevant source/workflow files.
- Corrected the CMake executable UID3 from the duplicated Step177 value 0xE000BEFD to the fresh UID3 0xE000BEFF, matching the workflow's E32 validation and SIS package UID.
- Found an additional diagnostic defect: the original code returned stage 5 both when eglMakeCurrent failed and when it succeeded, so the display could not distinguish the two outcomes.
- Updated the center-square status mapping: red=display/init failure; orange=no config; yellow=window-surface failure; blue=context failure; purple=eglMakeCurrent failure; green=eglMakeCurrent success.
- Updated the workflow's release description to match the actual stage colors and clarify that no GLES drawing calls are made.
- Source commits: CMake UID correction 26480c196e49483e84cd998f7585d89d8c76181c; result indicator correction 1c67372fdb69a070a423fa9b84031e5d9d84e9c8; workflow/release-note correction a52eb90e9e82679641160c6a43cc66cf1ecd9b80.
- The workflow is configured to run on pushes affecting the Step179 source or workflow. New CI result and SIS publication are pending verification. No test installer is available yet.
- Next: inspect the automatically triggered Actions run; if successful, verify the E32 UID/import table, SIS package paths, release asset size and SHA-256 before sending the installer link.
## 2026-12-09 — Step179 SIS built and published

- GitHub Actions run 48284256662 completed successfully; both `build-e32` and `package-sis` jobs concluded `success`.
- ARMv5 E32 compile/link and E32 validation passed, including UID3 0xE000BEFF and the `libgles_cm.dll` combined import check.
- S60 3rd Edition FP1 registration resource compilation and `makesis` packaging passed.
- Published release: https://github.com/Shakalx3/Shadowkey/releases/tag/shadowkey-step179-sis-48284256662
- SIS asset: `ShadowkeyStep179EGLSurfaceContext-48284256662.sis`, 27,436 bytes.
- SIS SHA-256 from the packaging job: `FECD78ABBD3468A3259AA12B137EE8E9E4E9E05FBA18D722B28E47888AC144DC`.
- Workflow artifact `shadowkey-step179-egl-initialize` (artifact ID 16271834311) was uploaded; artifact ZIP digest `1f4efb6b0fa457ed0c7d8a94a4fbf227b6572b58f90692f3aa5ac066176a35ad`.
- Device testing has not yet been performed. The installer tests EGL display/init, config selection, window surface, context creation and make-current. It does not yet draw a GLES scene.
- Next: install on Nokia N95 and report the center-square color after pressing the center key: red=display/init failure; orange=no config; yellow=window-surface failure; blue=context failure; purple=eglMakeCurrent failure; green=eglMakeCurrent success.

## 2026-12-09 — Step179 physical-device crash and Step180 incremental isolation

- User tested the published Step179 SIS on the Nokia N95 RM-320. The GDI interface and directional buttons remain responsive, but pressing the center/select key causes the application to crash.
- Step178 had already confirmed that eglGetDisplay, eglInitialize, and eglChooseConfig complete successfully on this device. Step179 executes those known-good calls and then immediately proceeds through native window-surface creation, EGL context creation, and eglMakeCurrent in one synchronous action.
- The device crash therefore narrows the fault to the later Step179 path, but does not yet identify which call is responsible. The leading hypothesis is eglCreateWindowSurface and the assumed RWindow native handle representation; incorrect candidate import ordinals for later functions also remain possible.
- Added Step180 under source_bundle/host/step180/ to separate the calls across individual center-key presses: first repeat display/init/config, then call window-surface creation, then context creation, then make-current. The center indicator records the last successfully completed stage, so the exact failing transition can be isolated without running all calls in one press.
- Added .github/workflows/step180-egl-incremental.yml, fresh UID3 0xE000BF00, and the matching libgles_cm.dll import proxy.
- Step180 source commits: model 5d9c15b7307e85ce165c977bd16b9fd8e1fc374a; window server dfc3d33e3ada49bf1ace981427d915dcf7093ebd; workflow correction 0816e5403452684c875b77d13915d27241a4c9ea.
- GitHub Actions runs 48285494328 and 48285522492 were triggered by the initial file additions and workflow correction; both were still in progress at the time of this log update. No Step180 SIS is verified or available yet.
- Physical-device diagnosis is pending. Once a verified Step180 installer is published, test the center key one stage at a time and report which press crashes (or which color remains). Do not attempt GLES drawing until the failing EGL transition is resolved.


## 2026-12-09 — Roadmap baseline and Step180 CI retry

- Added `docs/ROADMAP.md` as the project-wide engine roadmap, separating confirmed device results from prototypes and unimplemented work.
- The roadmap records the already validated model extraction/texturing path, embedded character pose data, Symbian platform baseline, and the known EGL milestones.
- It explicitly keeps OpenGL ES bring-up as the immediate priority: isolate EGL surface/context/make-current, then GLES clear, triangle, textured triangle and goblin rendering.
- Inspected Step180 run `48285522492`: the `build-e32` job failed before CMake configuration/compilation because downloading the Symbian toolchain wheel returned GitHub API `HTTP 403: rate limit exceeded`. Source validation passed; no E32 or SIS was produced. This is an infrastructure/download failure, not a compiler or EGL-source result.
- Requested a retry of the failed Step180 job using GitHub Actions' failed-job rerun endpoint. Retry outcome and any resulting SIS must be checked before device testing.
- Step180 source remains unchanged pending a verified build. Its purpose is still to run one EGL stage per center-key press so the crash after Step179 can be localized.

## 2026-12-09 — Step180 compile failure and source correction

- The Step180 retry passed toolchain download, source validation, import-proxy generation and CMake configuration, then failed during C++ compilation.
- Root cause: `source_bundle/host/step180/app.cc` and `window_server.h` contained literal backslash-n characters instead of actual line breaks. The compiler reported an unterminated `#ifndef` in the header.
- Corrected both files to use normal source line endings. This is a source-generation/formatting defect, not an EGL runtime finding.
- Fix commits: app.cc `3ba516e81e8d5e3d6956adf7131700ba2d247f3c`; window_server.h `f77208b0d32345af5ac77c3d8dc6294fcb491053`.
- The source changes trigger a fresh Step180 workflow run. Build/SIS and device test remain pending.


## 2026-12-09 — Mirror modern Symbian build dependencies into Shadowkey

- Added `.github/workflows/mirror-modern-symbian-sdk.yml` to mirror the pinned x86_64 Linux SDK archive, Python build-helper wheel, and upstream Apache-2.0 license into a dedicated Shadowkey GitHub Release.
- Published release `shadowkey-toolchain-v0.3.0`: https://github.com/Shakalx3/Shadowkey/releases/tag/shadowkey-toolchain-v0.3.0
- Mirrored SDK archive: 325,624,796 bytes; SHA-256 `9be830884a5fd1b9315ea1c11571810f7a50fa673851fa392bb397c6759fec3d`.
- Mirrored build-helper wheel: 4,243,776 bytes; SHA-256 `cba1b4a4da594569906ed7fd81c0577d3af284657a646daff83dd0d73e7d014e`.
- Both checksums passed before publication. The release also includes the upstream Apache-2.0 license and attribution README.
- Updated Step180 to download the pinned assets from Shadowkey's own release via direct HTTPS URLs and verify SHA-256, eliminating its dependency on the upstream `hpnkv/symbian-platform` release API.
- Mirror workflow run `48292161562` completed successfully. Step180 rebuild `48292217676` is now running against the mirrored dependencies; compilation and SIS packaging are still pending.


## 2026-12-09 — Step180 built and published

- Step180 run `48292217676` completed successfully; both `build-e32` and `package-sis` jobs passed.
- The build downloaded the mirrored Symbian SDK and build-helper from the Shadowkey release, verified both SHA-256 checksums, validated sources, configured CMake and compiled the ARMv5 E32 application.
- S60 FP1 registration resource compilation and SIS packaging both passed.
- Published installer: https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-step180-sis-48292217676/ShadowkeyStep180EGLIncremental-48292217676.sis
- SIS size: 27,440 bytes.
- Published asset SHA-256: `6aaea93487b5fc826dd9a037f98af9c829ca9d65da9521485d1cf81788d02ebc`.
- Release metadata confirms the exact asset is uploaded; workflow jobs and all packaging/publication steps are complete.
- Device test is now required. Install on Nokia N95 / S60 3rd Edition FP1. Press the center key once per stage: first display/init/config, second window surface, third context, fourth make-current. Report the last indicator color or the press that causes a crash. This build does not yet attempt GLES drawing.



## 2026-12-10 — Step183 physical-device milestone PASSED: EGL context made current

- **SUCCESSFUL DEVICE TEST:** Step183 was installed and tested on the physical Nokia N95 RM-320. The user advanced all four diagnostic stages and the indicator reached **purple**; no crash occurred during this test.
- Stage results: green = `eglGetDisplay` / `eglInitialize` / `eglChooseConfig` succeeded; yellow = 128×128 `eglCreatePbufferSurface` succeeded; blue = `eglCreateContext` succeeded; purple = `eglMakeCurrent` succeeded.
- **Milestone achieved:** EGL pbuffer surface creation, EGL context creation, and making that context current are confirmed working on the actual N95. This is a completed and successful milestone, not merely a build result.
- Scope limitation: this confirms the off-screen pbuffer path only. It does not confirm the native `RWindow` surface path, GLES drawing/readback, or hardware acceleration. Those remain separate follow-up milestones.

## 2026-12-10 — Step184 GLES 1.1 triangle/readback test built and published

- Added `source_bundle/host/step184/` and workflow `.github/workflows/step184-gles-triangle.yml`.
- Step184 retains the Step183 staged pbuffer EGL setup. On the fifth center-key press it calls GLES 1.1: sets a 128×128 viewport, clears the pbuffer blue, submits a white triangle using the vertex-array API, finishes rendering, then reads the center pixel with `glReadPixels`.
- The test reports success only if `glGetError` returns `GL_NO_ERROR` and the read-back center pixel contains the expected bright triangle color. Green-turquoise center indicator = readback check passed; salmon/red = GLES operation or pixel check failed. A crash is also a diagnostic result and must be reported separately.
- Added import-proxy entries for `glClear`, `glClearColor`, `glDrawArrays`, `glFinish`, `glGetError`, `glReadPixels`, `glViewport`, `glEnableClientState` and `glVertexPointer` in the combined `libgles_cm.dll` import.
- GitHub Actions run `48474902217` completed successfully. Both `build-e32` and `package-sis` jobs succeeded; ARMv5 E32 validation passed with UID3 `0xE000BF03`.
- Published release: https://github.com/Shakalx3/Shadowkey/releases/tag/shadowkey-step184-sis-48474902217
- Verified SIS asset: `ShadowkeyStep184GLESTriangle-48474902217.sis`, 27,920 bytes, state `uploaded`.
- Direct download: https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-step184-sis-48474902217/ShadowkeyStep184GLESTriangle-48474902217.sis
- SHA-256: `891ccba0d49721f7d39a6510ae01d9636e7c4ea22a6ea76822fbf39a7103aed1`; matches the packaging job log and GitHub release asset digest.
- Physical-device test pending. This is a pbuffer/off-screen GLES test; even a successful result proves GLES rendering/readback works, not yet that the native display surface is solved or that the GPU rather than a software fallback performed the rendering.


## 2026-12-10 — Step184 startup failure and Step185 dynamic GLES lookup

### Step184 physical-device result

- User installed Step184 and reported that Symbian displays **“Feature not supported”** before the application opens. The application therefore fails during launch, before the GDI interface or any diagnostic keypress.
- Step184 added static imports for nine GLES functions to the combined `libgles_cm.dll` import proxy. Step183, which imports only the EGL functions used by the pbuffer path, is confirmed working through `eglMakeCurrent` on the same RM-320.
- Leading hypothesis: one or more additional static GLES imports/ordinals are not accepted by the device loader. This is not yet proven; Step184 does not identify which import caused the startup rejection.

### Step185 — dynamic library and export lookup diagnostic

- Added `source_bundle/host/step185/` and workflow `.github/workflows/step185-dynamic-gles.yml`.
- Retained only the Step183-proven EGL static imports. Added `RLibrary::Load("libgles_cm.dll")` after the four successful EGL pbuffer stages.
- After DLL load, each GLES ordinal is resolved separately with `RLibrary::Lookup`: 117, 118, 142, 146, 162, 194, 243, 449 and 556. No GLES function is called in this diagnostic, so a missing export can be reported without invoking an unknown function address.
- Center-key stages: 1–4 repeat the known-good EGL pbuffer sequence; 5 loads the GLES DLL; 6–14 resolve the nine GLES exports in the order listed above. A red result means the DLL load or current ordinal lookup failed; the precise stage identifies which one. A crash must be reported separately.
- New application UID3: `0xE000BF04`. The source/workflow head used for the final build is `5989ec65302059a7bfdb96f529fb7bc6df346a65`.
- GitHub Actions run `48475967924` completed with conclusion **success**. Both `build-e32` and `package-sis` jobs succeeded:
  https://github.com/Shakalx3/Shadowkey/actions/runs/48475967924
- Verified release: https://github.com/Shakalx3/Shadowkey/releases/tag/shadowkey-step185-sis-48475967924
- Verified installer: `ShadowkeyStep185DynamicGLES-48475967924.sis`, 27,760 bytes, state `uploaded`.
- Direct download:
  https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-step185-sis-48475967924/ShadowkeyStep185DynamicGLES-48475967924.sis
- SHA-256: `fcf8d4bd92f94006e0aca5f0e0603636c5f8082a2919022ab1d12c90cc7fc724`; matches the packaging job log and GitHub release asset digest.
- **Physical-device test pending.** This build tests library loading and export lookup only. It does not call GLES, draw a triangle, prove GPU acceleration, or validate the native-window EGL surface.
- Next: install Step185 on the RM-320 and press the center key one stage at a time. Report the last indicator color or the exact stage that fails. If all nine exports resolve, test one GLES call in a separate incremental build.


## 2026-12-10 — Step185 device progress and Step186 numeric stage indicator

### Step185 physical-device result

- User installed Step185 on the Nokia N95 RM-320. The center indicator progressed through the reported sequence: green, light blue, orange, purple, lime, blue, orange, purple, dark blue, sand and blue.
- Interpreting the 11 successive states as stages 1–11, the diagnostic appears to have passed EGL display/config, pbuffer, context, make-current, dynamic `libgles_cm.dll` load, and GLES ordinal lookups through ordinal 194 (`glReadPixels`). The color descriptions are approximate, so the exact stage-to-color mapping should be confirmed by the numeric diagnostic.
- Stages 12–14 (ordinals 243, 449 and 556) remain unconfirmed.

### Step186 — numeric stage display

- Added `source_bundle/host/step186/` and workflow `.github/workflows/step186-numeric-gles.yml`.
- Replaced color-only center status with a neutral dark center and a two-digit seven-segment numeric display. `00` is the initial state; `01`–`04` are the EGL stages; `05` is dynamic GLES DLL loading; `06`–`14` are individual export lookups. Failure codes are shown as `81`–`95` (negative internal stage values -1 through -15 mapped to a positive visible range).
- Corrected the segment rectangle geometry and the workflow's self-trigger path before the final build.
- Final source/workflow head: `c01864deec78a729e10dcc8ee48c748dc9075b8e`.
- GitHub Actions run `48477788977` completed with conclusion **success**. Both ARMv5 E32 build and SIS packaging/publication succeeded:
  https://github.com/Shakalx3/Shadowkey/actions/runs/48477788977
- Verified release: https://github.com/Shakalx3/Shadowkey/releases/tag/shadowkey-step186-sis-48477788977
- Verified installer: `ShadowkeyStep186NumericGLES-48477788977.sis`, 27,960 bytes, state `uploaded`.
- Direct download:
  https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-step186-sis-48477788977/ShadowkeyStep186NumericGLES-48477788977.sis
- SHA-256: `07705d1969ad0c75f6e69616a7065a6ca4d8b8a11bcccf55c3e1900e878ffb41`; matches the packaging job log and GitHub release asset digest.
- Physical-device test pending. The diagnostic still only loads the GLES library and resolves export addresses; it does not call GLES, draw, or prove hardware acceleration.
- Next: install Step186. Check the displayed two-digit values, then continue from 11 through 14. Report the final number or any error number/crash.


## 2026-12-10 — Step187 source committed; CI triggered

- Corrected the Step186 result interpretation from the exact Step186 source mapping: visible error `92` is internal `-12`; lookup index 5 maps to ordinal `194`. The last successful display `10` corresponds to ordinal `162`. Ordinal `243` is the following lookup, not the reported failure.
- Step187 preserves the proven EGL and dynamic-library load sequence, and changes only progression after GLES export lookup: it records/displays a failed lookup code but increments an independent lookup cursor, so the next center press continues to the next ordinal. Failures during EGL setup or DLL loading still stop the sequence.
- Added Step187 as a separate application with UID3 `0xE000BF06`; Step186 remains untouched as the prior baseline.
- Corrected the workflow push path to match the actual workflow filename `.github/workflows/step187-continuing-gles.yml`. Renamed the CMake proxy variable and model header guard to Step187 identifiers.
- Source is on branch `step187-continue-gles-ordinal-diagnostics`; this branch is intentionally separate from `main` until the new workflow is verified.
- CI run, build conclusion, SIS asset, and device result: pending. No installer link is available until CI completes and the release asset is verified.
- Next: verify the triggered ARMv5 build and SIS packaging. If CI passes, install Step187 and continue after error `92`; report each displayed stage/error through stage `14`. No GLES function calls or drawing are included.


### Step187 CI failure and correction

- First Step187 workflow run `48479051756` reached ARMv5 compilation but failed because `app.cc` includes `window_server.h` and that header had not been copied into the new Step187 source directory. The failure occurred at compile time; no E32 or SIS was produced.
- Added `source_bundle/host/step187/window_server.h` with the Step187-specific include guard and `GuiWindowServerMain()` declaration. The correction was committed directly to `main` as `7038ab1648072231273a7124a42f12cc1a33611a`. This path is covered by the workflow push filter, so a fresh CI run should start automatically.
- The first CI failure and this correction are recorded here. SIS packaging and device test remain pending; do not install or distribute an unverified artifact.


### Step187 physical-device result

- User installed Step187 and tested it on the Nokia N95 RM-320. It reaches displayed stage `10`, then the four remaining lookups display errors `92`, `93`, `94` and `95` in sequence.
- With the Step187 mapping, these are lookup failures for ordinals 194, 243, 449 and 556 respectively. The important result is that Step187 successfully continues after each failed lookup instead of stopping at the first one; the continuation logic is working as intended.
- Ordinals 117, 118, 142, 146 and 162 resolve successfully; the four later candidate ordinals do not resolve through `RLibrary::Lookup` on this device. This does not yet prove that the corresponding GLES functions are absent under all names or in all library variants; it only proves these ordinal lookups fail.
- Step187 did not call GLES functions and did not attempt rendering. No GPU acceleration conclusion can be drawn from this test.
- Next investigation: verify the device's actual `libgles_cm.dll` export table / ABI and identify the correct entry points for the next GLES test. Do not blindly call the failed addresses or add static imports. Preserve the known-good Step183/Step187 EGL startup path.


### Step187 follow-up: GLES ordinal candidates were not grounded

- External reverse-engineering reference for a Nokia 5320 / Symbian OS 9.3 ROM reports that its `libgles_cm.dll` has 175 exports and identifies `glClear` at ordinal 31; it also confirms the EGL ordinals used by our known-good setup (1, 3, 14, 17, 18). This is a different handset/ROM from the target N95 RM-320, so it is a useful lead, not proof of the N95's exact export table.
- Consequence: the Step185/186/187 GLES candidate list (117, 118, 142, 146, 162, 194, 243, 449, 556) was not backed by a verified N95 export map. In particular, 194, 243, 449 and 556 are outside the 175-export table in that related Nokia ROM, consistent with the four observed lookup failures. The previous interpretation that the first five successful ordinals were particular named GLES APIs is not established and must not be repeated as fact.
- A separate Symbian launcher capability probe in that ROM resolves a set of 42 GLES ordinals (12, 13, 11, 18, 132, 90, 82, 98, 52, 56, 67, 29, 57, 53, 141, 121, 30, 47, 140, 7, 1, 133, 126, 15, 134, 135, 131, 125, 128, 120, 130, 38, 55, 21, 3, 42, 22, 8, 70, 68, 17, 23). These are candidate ordinals from a different device ROM; function-name mapping and applicability to N95 must be established before use.
- Next: obtain the S60 3rd Edition FP1 OpenGL ES 1.1 import library/export definition or inspect the actual N95 ROM's `libgles_cm.dll` export directory. Then build a minimal one-function test using a verified name/ordinal pair. Do not call arbitrary successfully-resolved ordinals: a non-null address does not identify its function signature.
- Reference: https://binarybacktrace.com/symbian-bible (graphics path, Nokia 5320 ROM analysis); S60 3rd Edition FP1 OpenGL ES 1.1 SDK/import-library background: https://www.cnblogs.com/SunWentao/archive/2008/09/19/1294231.html.


## 2026-12-10 — Step188 first procedural 3D dungeon scene

- User requested moving beyond isolated model display to a visible 3D scene.
- Preserved the validated Step165 goblin mesh/texture decoder and CPU textured triangle rasterizer; did not replace the known-good geometry or UV pipeline.
- Added a procedural perspective room to the same framebuffer: floor tile grid, side walls, and rear wall. The goblin is drawn afterward with the existing depth buffer so it appears in front of the room.
- This is intentionally a first scene proof using the known-working Window Server/GDI path. It does **not** yet use GLES or establish GPU acceleration; the GLES path remains a separate investigation after the scene is visible.
- New source: `source_bundle/host/step188/`; workflow: `.github/workflows/step188-dungeon-scene.yml`; fresh UID3: `0xE000BF07`.
- Commits: main scene source `f947eb8db6b9bc6e1ebb844fff47751d7e8fddbd`; CMake `c79cd3dd7838c596d651e2fe221b12e8c4be0918`; workflow `510317e9bc1ea0ac0f0a02f6857618387c21b7b0`; workflow trigger correction `366df0c23ee726e68b2baa6aa1758ff7b78aef7d`; registration resource `c8b3d01f02b175008f33003d7cb139059a4abded`.
- GitHub Actions run `48480626668`: https://github.com/Shakalx3/Shadowkey/actions/runs/48480626668. At log time the ARMv5 build job was still in progress; no E32 or SIS success is claimed yet.
- Next: verify compilation, SIS packaging, and release asset. Only then send the installer for physical N95 testing. The device test must confirm that the room and goblin both appear and that animation remains usable.


### Step188 first CI attempt and corrected rebuild

- First run `48480626668` compiled and validated the ARMv5 E32 successfully, but SIS packaging failed because the workflow started before the Step188 registration resource had been committed. The log shows `ShadowkeyStep188Scene_reg.rss: No such file or directory`; this was a commit-order issue, not a C++ or E32 compile error.
- Added the missing Step188 registration resource with UID3 `0xE000BF07` in commit `c8b3d01f02b175008f33003d7cb139059a4abded`. The source/workflow trigger then ran again.
- Corrected run `48480630759` completed successfully: both `build-e32` and `package-sis` passed, including ARMv5 E32 validation, registration-resource compilation, SIS creation and publication.
- Verified release: https://github.com/Shakalx3/Shadowkey/releases/tag/shadowkey-step188-sis-48480630759
- Verified installer: `ShadowkeyStep188Scene-48480630759.sis` (87,252 bytes; release state `uploaded`).
- Direct download: https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-step188-sis-48480630759/ShadowkeyStep188Scene-48480630759.sis
- SHA-256: `92fd484ad5c4474517fc7e789d00907bec1b8d2f16343e6f911c26f1e5be49c3`.
- Build and publication are verified. Physical Nokia N95 scene appearance, frame rate, and animation are still **untested**.
- Next: install this SIS on the RM-320 and confirm whether the goblin appears inside the room, whether the floor/walls are visible, and whether the scene remains responsive.


## 2026-12-10 — Step188 physical test and Step189 scene visibility/performance revision

- User tested Step188 on the physical Nokia N95 and supplied a photograph.
- Confirmed device result: goblin mesh and texture render; dungeon walls are not visibly distinguishable; playback is not sufficiently smooth.
- Step189 keeps the validated goblin extraction and textured software renderer, but replaces the hard-to-see projected wall-line backdrop with a high-contrast screen-space perspective room: rear wall masonry courses, receding side-wall courses, and a brighter tiled floor.
- Reduced full textured-model redraw frequency from approximately 30 to 15 updates per second and advances the embedded goblin pose every second render update; yaw increment was doubled to preserve approximately the same rotation speed.
- New source: `source_bundle/host/step189/main.cpp`; separate UID3 `0xE000BF08`; new workflow `.github/workflows/step189-dungeon-scene.yml`.
- Commits: source `6f557f2c85574e9b421d78f3ac64289afbb60f97`; CMake `f7347df8709aa261d72268737eb58dbe82794a8e`; registration resource `f0695494c490121b0a26d2d4cfc957e857176b21`; workflow `c2d34b0a074bb450e24c2475507e13657159d982`.
- GitHub Actions run `48485682582`: both `build-e32` and `package-sis` completed with conclusion **success**.
- Verified release tag: `shadowkey-step189-sis-48485682582`.
- Verified SIS: `ShadowkeyStep189Scene-48485682582.sis` (87,240 bytes).
- Direct download: https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-step189-sis-48485682582/ShadowkeyStep189Scene-48485682582.sis
- Physical device result for Step189 is pending. The 15 Hz redraw cap is a performance experiment, not a measured FPS guarantee.


## 2026-12-10 — Step190: first GLES command execution test

### Why this is a staged conversion

- User tested Step189 on the physical Nokia N95: goblin remained visible, textured dungeon walls were still absent, and performance did not improve.
- The Step188/189 scene is CPU-rendered through the GDI framebuffer. Changing the timer interval did not materially reduce the rendering cost, so further GDI-only tuning is not the right path.
- The known-good Step183 EGL pbuffer sequence remains the starting point. It proves EGL display/configuration, pbuffer creation, context creation and `eglMakeCurrent`, but does not prove that GLES draw calls execute.
- Research confirmed the S60 3rd Edition FP1 development path uses `libgles_cm.dll`, `libgles_cm.lib/.dso`, and the GLES/EGL headers. A public Symbian GLES export definition and a separate Nokia 5320 ROM analysis agree on the standard core ordinal mapping (for example `glClear @31`, `glClearColor @32`, `glDrawArrays @54`, `glGetError @68`, `glReadPixels @107`, `glVertexPointer @130`, `glViewport @131`). This is strong ABI evidence, but it is not yet a dump of the target N95 RM-320 firmware. See https://swiftshader.googlesource.com/SwiftShader.git/+/543629bc5aa7bd6e4149a3dce5343c615523a986/src/OpenGL/libGLES_CM/libGLES_CM.def and https://binarybacktrace.com/symbian-bible.
- Therefore Step190 resolves these core entry points dynamically from `libgles_cm.dll` instead of adding guessed static GLES imports. It creates the already proven EGL pbuffer, executes GLES clear + client-array triangle draw, reads pixels back, and displays the result through Window Server/GDI. This isolates GLES command execution while avoiding the previously problematic native EGL window-surface path.
- Step190 is a GLES pipeline proof, **not yet the full goblin-and-room conversion**. It intentionally does not claim GPU acceleration; the actual renderer string and hardware/software path still need to be established on-device.

### Source/build/release

- New source: `source_bundle/host/step190/main.cpp`; CMake target `ShadowkeyStep190GLESScene`; UID3 `0xE000BF09`; workflow `.github/workflows/step190-gles-scene.yml`.
- Core GLES ordinal candidates used: clear 31, clear-color 32, color 38, draw-arrays 54, enable-client-state 57, finish 58, get-error 68, read-pixels 107, vertex-pointer 130, viewport 131. Each is checked for a non-null lookup before any GL call. These mappings remain subject to physical N95 verification.
- Commits: source `326c43af87c1ad941d4c09345b44733ea660b967`; CMake `80d91f523ac0ddb53b92a549a0afb24aed4b6122`; registration resource `03cedb24e0fb9ec099ba048b4b9852d8d4dae953`; main-entry correction `f87f4066afb11dd09bd2e72bbb6b4aeebb88c81f`; workflow path/target correction `37af5ae57ce0377af3dc57cebec3fe4c750d203d`; registration metadata correction `4e40c980ef645b762a4ed24f2b893c68bc264296`.
- CI attempts: run `48486928393` failed at source validation because the workflow still expected Step183 file names; run `48486945621` compiled the E32 but SIS packaging used the old RSS filename; both were workflow integration errors, not GLES compile errors.
- Corrected run `48486961079` completed successfully: ARMv5 E32 compilation and Windows SIS packaging/publication both passed.
- Verified release: https://github.com/Shakalx3/Shadowkey/releases/tag/shadowkey-step190-sis-48486961079
- Verified installer: `ShadowkeyStep190GLESScene-48486961079.sis` (28,144 bytes).
- SHA-256: `ED082D8EECC07A1CC8D8762F9B69E6A6139F5A09E4A4A62092DAF06657CA9CB6`.
- Direct download: https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-step190-sis-48486961079/ShadowkeyStep190GLESScene-48486961079.sis
- Physical N95 test pending. Expected visible output is a dark blue background with a bright green GLES triangle. If it appears, actual GLES calls and pbuffer readback work; if the app exits/crashes or shows the error screen, the export ABI or pbuffer setup still needs correction.
- Next: use the device result to validate the core function mapping. Then move the existing goblin mesh/texture and a true textured stone-room mesh into GLES, initially retaining pbuffer readback until a native window surface is separately proven. Query `GL_RENDERER` before making any hardware-acceleration claim.


## 2026-12-10 — Step190 physical-device failure: full handset freeze

- User tested the published Step190 GLES command-execution SIS on the physical Nokia N95 RM-320.
- Device result: the application/test hard-freezes the phone (user wording: “Намертво вешает телефон”). This is more severe than a normal application exit or a visible Symbian error screen.
- Step190 is quarantined: do not ask the user to repeat the test and do not use this build as a base for further device testing.
- The result disproves the assumption that the Step190 ordinal/signature set is safe to invoke on the target firmware. The exact failing call is not identified because the test makes a sequence of dynamically resolved GLES calls without per-call checkpoints.
- Highest-risk area is the unverified RLibrary::Lookup ordinal-to-function mapping and associated function-pointer ABI. A non-null lookup does not prove that the address is the named GLES function; invoking a mismatched entry can corrupt execution or hang the device. Pbuffer allocation/readback size and EGL teardown are additional areas to audit, but are not established causes.
- Preserve Step183/Step187 as the last known-good EGL/library diagnostic baselines and Step189 as the known GDI/software-renderer scene baseline. Do not modify those baselines.
- Next: audit the exact N95 RM-320 GLES export table/API definitions; isolate any future GLES call behind one verified function and a bounded diagnostic checkpoint. Until then continue from the software renderer and optimize it independently.


## 2026-12-10 — Step191 software rasterizer incremental interpolation

- User confirmed the handset recovered after removing Step190 and chose to continue with the CPU/software renderer. Step190 remains quarantined; no further GLES test is planned in this iteration.
- Started Step191 from the Step189 GDI/software-renderer source, preserving the validated goblin mesh, embedded animation poses, UVs, texture decoder, and scene backdrop.
- Reworked the textured-triangle inner loop to calculate barycentric coordinates at the first pixel center and advance them incrementally across each scanline. This removes repeated per-pixel cross products and barycentric divisions. Reciprocal depth and perspective-correct `u/z` and `v/z` are also stepped incrementally; one reciprocal is shared by both UV coordinates for a covered pixel.
- The change does not yet introduce fixed-point arithmetic, backface culling, reduced resolution, or buffer caching. Those remain separate follow-up optimizations so visual regressions can be isolated.
- Source commits: initial rasterizer change `3339ec0b85409dc2afb928e2a6dd5a51dd4b15ba`; cleanup of unused gradient intermediates `fbd68fad6e90e7a6df208dbb3abcfbf9f24087fa`.
- Build workflow, ARMv5 E32/SIS result, and release asset: pending verification. No installer is ready until the workflow and release asset are confirmed.
- Physical N95 test: pending. First compare texture seams, transparency, silhouette, animation, and responsiveness against Step189. Do not claim a measured FPS gain until the user tests it on-device.
- Next: verify CI. If successful, publish a versioned Step191 SIS and test it on the N95; then decide whether to reuse projected/depth buffers or move to fixed-point scanline interpolation.


## 2026-12-10 — Step192 interpolated goblin animation poses

- User reported that Step191 made rotation visibly smoother, while the goblin's source animation still looked stepped. User approved adding intermediate animation poses.
- Implemented linear interpolation of corresponding model-space XYZ vertices between adjacent embedded geometry frames. The model retains the same topology, face indices, UVs, texture, and source animation data.
- Animation playback now advances by 0.5 source frames per rendered update (the previous code advanced by one source frame every other update). This preserves the prior average source-frame playback rate while rendering one interpolated midpoint between each original pair of poses.
- Interpolation is applied before projection, so the existing perspective projection and software triangle rasterizer remain unchanged. No additional mesh topology or source animation frames are fabricated.
- Main source commit: `31848dfb1ebc0b504cf1b37b5649558a4cd675dc`. Workflow trigger comment commit: `45cd741dbafaec0b79610d5c03e77b313e83e8a3`.
- ARMv5/SIS workflow and physical-device validation are not yet confirmed. Do not distribute or test a new SIS until the workflow reports success and the release asset is verified.
- Visual validation should check limbs/torso for linear-blend distortion, texture stability, and animation cadence. If linear interpolation causes rubbery motion, next option is eased interpolation or per-joint/skinned animation only if the model format exposes the required structure.


## 2026-12-10 — Step193 animation speed adjustment

- User tested Step192 and confirmed vertex interpolation works without visible deformation; movement is smoother but feels too slow.
- Increased the continuous animation-position increment from 0.5 to 0.75 source frames per rendered update. This is a 1.5x playback-speed increase while preserving per-update interpolation between source poses.
- No model, topology, texture, UV, renderer, or timer changes.
- Source commit: `71afddd49e0098806f5daf475e8eaa0e5c9a5907`; workflow trigger commit: `a33175c2b927eea348bbf3a2c4e9670fcde26ccb`.
- Awaiting ARMv5/SIS workflow success and verified release asset; device test remains pending.


## 2026-12-10 — Step194 higher-rate interpolated animation

- User confirmed Step193 works and requested a slightly faster animation with more intermediate poses.
- Increased the render/update timer from 33,333 us (~30 Hz) to 25,000 us (40 Hz), creating 33% more animation samples per second if the N95 can sustain the workload.
- Increased source-animation progression from 0.75 to 0.675 frame per update. At 40 updates/s this is 27 source frames/s versus 22.5 in Step193, a 20% playback-speed increase.
- Reduced per-update yaw increment proportionally (stepSin 0.017451, stepCos 0.999848) to keep model rotation speed approximately unchanged despite the higher update rate.
- Initial timer delay adjusted from 66,666 us to 50,000 us.
- Source commit: `f24b355dc9a64ffa930e9a7d3db736cab156d5db`; workflow trigger commit: `d6b1c8de45cfc7fd7b664786793cda37a181eeb8`.
- Main risk: CPU software rasterizer may not sustain 40 Hz on N95; the shorter timer is a requested sampling target, not a measured frame-rate guarantee. Device test required.


## 2026-12-10 — Step195 faster animation playback

- User tested Step194: movement is smooth, but animation playback still feels slow.
- Increased animation-position progression from 0.675 to 0.9 source frames per rendered update while retaining the 40 Hz update target. Nominal progression is now 36 source frames/s, 33.3% faster than Step194's 27 source frames/s.
- Because progression remains fractional (0.9), interpolation is retained rather than reverting to direct source-pose stepping. The 40 Hz timer, rotation speed, model, texture, and rasterizer are unchanged.
- Source commit: `1031f5d5cd4a07fb4a999d37b0a028edebbd032e`; workflow trigger commit: `aa4ae3caf8e5db1167fb1a7f7cc7ea3707335708`.
- Awaiting CI and verified SIS release; physical-device playback test pending.


## 2026-12-10 — Step196: slightly faster goblin playback and rendered-FPS HUD

- User tested Step195 and reported that playback speed is almost right; requested a small further increase and an FPS counter.
- Increased animation progression from 0.9 to 0.99 source frames per 40 Hz update (nominally 39.6 source frames/s, 10% faster than Step195). Fractional progression and vertex interpolation remain enabled.
- Added a compact green FPS label in the upper-left corner. The counter increments on actual Window Server redraw/presentation events and calculates frames per second over an approximately one-second window; it does not report the timer's requested 40 Hz as if that were measured performance.
- FPS is a diagnostic display only; no renderer, mesh, UV, texture, depth-buffer, or GLES changes were made. Step190 remains quarantined.
- Updated the SIS release tag, release title, published SIS filename, and workflow artifact name to identify this build as Step196. Internal source directory and executable/resource names remain Step189 for compatibility; the published installer filename and release are Step196.
- Source commit: `fc27ff04fe1d502fb892ae32f7ec15c515065171`.
- Workflow naming commit: `747836526366d3651398647bd51f5d79d04df5a1`.
- ARMv5 compile, SIS packaging, release publication, and physical-device FPS/playback validation: pending.
- Next: verify both CI jobs and the exact Step196 release asset before sending the installer for Nokia N95 testing.


## 2026-12-10 — Step197 crash isolation: framebuffer FPS overlay

- User tested Step196 on the Nokia N95 and reported that the goblin appears briefly, then the application crashes. Device failure is recorded; no claim is made about the exact root cause.
- Reviewed the Step196 source diff. The two notable changes from Step195 were the animation increment (0.9 to 0.99) and drawing FPS text through `CWindowGc::DrawText` during Window Server redraw handling.
- To isolate these changes, Step197 restores the Step195 animation increment (0.9 source frames per 40 Hz update) and removes the `CWindowGc::DrawText` calls.
- The FPS indicator is now rasterized as a tiny 3×5 bitmap glyph overlay directly into the existing EColor64K framebuffer while its heap is already locked. This avoids the new font/text drawing calls in the redraw handler. The measured counter still uses Window Server redraw events over an approximately one-second interval.
- Changed files: `source_bundle/host/step189/main.cpp` and `.github/workflows/step189-dungeon-scene.yml`.
- Source commit: `3a8357d5f61cbd195df204ba8277ae1324274c02`.
- Workflow label commit: `897ea7ff51ca17624fdc6a15e4884533fbd4045c`.
- ARMv5 build, SIS packaging, release publication, and Step197 physical-device test: pending. Do not treat successful compilation as proof that the crash is fixed.
- Next: verify both CI jobs and the exact SIS asset, then have the user test whether the app remains open, whether the goblin animates, and whether the FPS counter is visible.


## Step198 — visible FPS overlay (2026-12-10)
- Based on device test of Step197: goblin renders and animation runs, but the FPS counter is not visible.
- Kept the Step197 render loop, animation rate (0.9 source frames per 40Hz update), and completed-redraw FPS measurement unchanged.
- Changed only the framebuffer overlay: added a small opaque black backing panel and bright green RGB565 glyphs, positioned at the upper-left corner for contrast.
- Build is triggered by commit c50187f14814296277c69de2b2dc56f08da29435; installer publication is pending CI.


## Step199 — CPU renderer scratch-buffer reuse (2026-12-10)
- User tested Step198 and reported a measured peak of approximately 7 FPS on the Nokia N95. This is the first device-side FPS baseline; the 40 Hz timer is only a requested update cadence, not achieved performance.
- Optimization pass 1 targets avoidable heap and memory-bandwidth overhead without changing rendering output or animation playback:
  - Moved projected-vertex and depth-buffer allocations out of `DrawTexturedModel`; both scratch buffers are now allocated once for the viewer session and reused for every frame.
  - Removed per-frame `User::Alloc/User::Free` calls, reducing allocator work and heap fragmentation risk.
  - Changed framebuffer/depth initialization to touch only visible pixels (`aWidth`) rather than the full scanline stride, avoiding writes to unused row padding.
  - Kept the same floating-point projection, perspective-correct UV mapping, depth test, texture sampling, FPS measurement, 40 Hz timer request, and 0.9 source-frame animation increment. No GLES changes.
- Source commit: `6d70a591f80dc3f7135c4c692f693fe0e911b8bf`.
- Expected impact: modest but low-risk reduction in per-frame overhead; actual gain must be measured on the N95. No FPS improvement is claimed before device testing.
- Next optimization candidates after this baseline: profile/replace per-pixel perspective division with span/block stepping; consider fixed-point depth/edge arithmetic; reduce overdraw and invisible-face work only after validating winding/culling.
- Build, SIS publication, and physical-device validation: pending.


## Step200 — compact 16-bit depth buffer (2026-12-10)
- User tested Step199 and reported no measurable improvement: approximately 6–7 FPS, versus 7 FPS before. Step199's scratch-buffer reuse is retained as a safe baseline but did not materially reduce the dominant cost.
- Optimization pass 2 reduces depth-buffer bandwidth and memory footprint:
  - Replaced the per-pixel `TReal` depth buffer (8 bytes per pixel on this target) with a `TUint16` quantized reciprocal-depth buffer (2 bytes per pixel).
  - Quantization uses `depthKey = round(invDepth * 20000)`; the current camera near plane (0.7) yields a maximum expected key around 28,572, safely within 16 bits.
  - Depth buffer allocation and clearing now use one quarter of the previous memory; per-pixel depth comparisons/stores use integers.
  - Transparent texels still do not update depth; perspective-correct texture coordinates and geometry interpolation are unchanged.
- This is a deliberate precision/performance tradeoff. Close coplanar surfaces may quantize to equal depth; inspect the goblin for missing/flickering surfaces on device. No FPS gain is claimed until measured.
- Source commit: `b19812cca5ece7074920d54316e8a2d5621db8c3`.
- Step199 result: no measurable FPS improvement. Step200 build and device validation pending.


## Step200 — compile correction (2026-12-10)
- First CI attempt for source commit `b19812cca5ece7074920d54316e8a2d5621db8c3`, run `48496342805`, failed during ARMv5 compilation; `package-sis` was skipped.
- Compiler diagnostics identified a stale local declaration in `RunViewer`: the allocated depth buffer was cast to `TUint16*` but assigned to a `TReal*`, and that stale pointer type also failed the `DrawTexturedModel` call signature.
- Corrected the local buffer declaration to `TUint16*`. No renderer algorithm or quantization constants changed.
- Fix commit: `cea2665279ef836f4b539611ec7e0c865e5a54e1`.
- New ARMv5/SIS workflow run and release asset: pending verification. The installer is not ready until both jobs succeed and the release asset is confirmed.


## Step201 — fixed-point rasterizer and runtime diagnostics (2026-12-10)
- User reported Step200 launches but performance regressed slightly to approximately 5–6 FPS.
- Began an experimental fixed-point rasterization pass while retaining Step200 as the rollback baseline.
- Replaced the triangle inner-loop barycentric, depth, and UV stepping with integer Q16.16 incremental arithmetic. Removed per-pixel floating-point reciprocal/division by switching this experimental pass to affine screen-space UV interpolation. This can introduce some texture perspective distortion, which must be checked on the device.
- Kept vertex projection and pose interpolation floating-point for now; this isolates the highest-frequency pixel loop rather than converting every subsystem at once.
- Added a compact on-screen diagnostic panel:
  - FPS: Window Server redraw/presentation rate.
  - CPU: approximate percentage of the 25 ms render/update budget spent rendering; this is viewer render-thread occupancy, not whole-device CPU utilization.
  - MEM: total allocated bytes on the application's default heap, in MiB (not total system RAM).
- The memory figure is sampled with User::AllocSize; it reports allocated application heap bytes, not free memory or system-wide RAM.
- Build and device validation pending. Compare FPS, texture mapping, depth stability, and goblin silhouette against Step200 before accepting the optimization.


## Step202 — perspective-correct UV interpolation attempt (2026-12-10)

- Replaced affine UV interpolation with perspective-correct interpolation in blocks of eight pixels, using 64-bit division at each block boundary.
- The build completed, but the physical Nokia N95 test regressed to approximately 3 FPS. This approach was rejected for performance and is not the accepted baseline.
- Source commit: `6836e9af0ffaf8a6f3d8ff1b0e73a5c103bd2e22`.
- Device result: **failed performance target**; texture mapping was restored, but the frame rate was unacceptable.


## Step203 — scanline perspective-correct UV interpolation (2026-12-10)

- Changed perspective correction to calculate perspective-correct UV values at each scanline's start and end, then interpolate across that scanline. This reduced division frequency compared with Step202 while preserving the original triangle geometry.
- Source commit: `6982713893d1306023f7ccb3ae9210723f9afdfd`; workflow run `48499484151`.
- Physical N95 result: texture mapping looked correct, but performance was only approximately 5–6 FPS. Better visual correctness, but still too slow for the preferred target.


## Step204 — fast affine interpolation with centroid UV correction (2026-12-10)

- Returned to the Step201 fixed-point affine rasterizer and added a lightweight per-triangle centroid-derived UV correction, avoiding the scanline perspective divisions.
- Source commit: `2c0737df66d0ac7cbc52dcda5b917b7ecb4149ad`; workflow run `48500213597`.
- Physical N95 result: approximately 12 FPS, but the goblin texture remained visibly distorted. This was not accepted as a visual success.


## Step205 — reciprocal lookup acceleration for perspective-correct UVs (2026-12-10)

- Started from the Step203 scanline perspective-correct renderer and replaced repeated 64-bit divisions with a normalized reciprocal lookup table and reciprocal-based span stepping.
- Added `FastDivideQ16`, using a 1,024-entry reciprocal table, and used reciprocal multiplication to step UVs across each scanline. The goal was to recover performance without returning to the visibly distorted affine mapping.
- Source commit: `40cbcc0ab296dea80ef3963836bd2431fdc1501b`.
- GitHub Actions run `48500912853` completed successfully:
  https://github.com/Shakalx3/Shadowkey/actions/runs/48500912853
- Both `build-e32` and `package-sis` jobs succeeded. The SIS was published and verified:
  - Release tag: `shadowkey-step201-sis-48500912853` (workflow naming remains stale; this is the Step205 code).
  - Asset: `ShadowkeyStep201-48500912853.sis` (90,200 bytes).
  - Direct download: https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-step201-sis-48500912853/ShadowkeyStep201-48500912853.sis
- Physical Nokia N95 RM-320 test: **successful**. User confirmed the goblin texture is correct and measured approximately 10 FPS. User considers this acceptable for now, while preferring further improvement if it can be achieved without sacrificing texture correctness.
- Step205 is accepted as the current known-good renderer baseline. Keep its texture mapping and performance as the comparison point for future optimization. Do not replace it with a faster but visibly distorted renderer without the user's approval.
- Future fallback idea, not yet implemented: retain the fast affine rasterizer and pre-subdivide only large triangles (a PS1-style approach) to reduce visible texture warping. Treat this as an experiment; additional triangles may increase rasterization cost, so benchmark on device before accepting it.
- Next: preserve Step205 as the stable baseline. Any later optimization should be isolated, reversible, and compared on the physical N95 for both texture correctness and FPS.


## Step206 — Crypt3 prop placement and mesh extraction groundwork (2026-12-10)

- Selected Crypt3 as the first compact dungeon test candidate: its entity table contains 129 placements, compared with 292 in Crypt2. This is a placement-count comparison, not a claim that Crypt3 has smaller traversable area.
- Confirmed the Crypt3 entity table format: 4-byte count followed by 129 records of 72 bytes. Position fields X/Y/Z and the yaw candidate are signed 8.8 values scaled by 1/256; script names are stored in the record. The coordinate scale agrees with the existing UmbraKeth path analysis.
- Added `tools/export_native_crypt3_props.py`. It reads `Crypt3.ent`, `Crypt3_models.txt`, `models.idx`, and `models.huge`; accepts only explicit script-to-model filename mappings; deduplicates co-located chest state records; and exports a C++ header plus JSON manifest. It deliberately skips sprites and creatures rather than guessing a mesh mapping.
- Explicitly extracted seven static textured prop meshes:
  - slot 5 `sbarrel.bin`: 15 vertices, 26 faces;
  - slot 15 `chest_closed.bin`: 15 vertices, 26 faces;
  - slot 38 `ironmaiden.bin`: 24 vertices, 34 faces;
  - slot 46 `aletap.bin`: 24 vertices, 36 faces;
  - slot 48 `crate.bin`: 8 vertices, 12 faces;
  - slot 76 `brazier.bin`: 24 vertices, 29 faces;
  - slot 82 `urn.bin`: 21 vertices, 35 faces.
- Exported 20 static prop placements with original X/Y/Z and yaw candidates. The 60 torches, five weapon racks, skull piles, spiderwebs, skeletons, doors, and creatures are currently skipped because their script-to-3D-mesh mapping is not yet validated or they are sprite/script-driven resources. They are not silently replaced.
- Initial exporter run `48502203188` completed its build but exposed a parser issue: entity script strings were not terminated at NUL, so no mappings matched. Fixed the parser to split at the actual NUL byte in commit `9631a86fc083bb2cb770d5805b2c0dec38cf4ce5`.
- Corrected workflow run `48502405311`: export step succeeded, ARMv5 E32 compile succeeded, and the manifest reports exactly 7 prop meshes and 20 placements. Run URL: https://github.com/Shakalx3/Shadowkey/actions/runs/48502405311
- This is an extraction/build validation only. The generated prop data is not yet connected to the renderer; no new dungeon scene or fog-of-war/draw-distance behavior is claimed, and the SIS from this workflow must not be presented as the dungeon test.
- Next: integrate the original Crypt3 grid as dungeon geometry, place the 20 extracted meshes in world coordinates, add a configurable far clip with Silent Hill-style distance fog, and cull props beyond that distance. Validate camera/world axes and yaw using a fixed test view before adding player movement. Preserve Step205 as the visual/performance baseline.


## 2026-12-10 — Crypt3 first-person test scene replaces the diagnostic room

- User clarified that the first installer must already contain Crypt3; a separate empty-scene control test is not useful.
- User explicitly approved omitting floor and ceiling textures to reduce N95 workload.
- Updated `tools/export_native_crypt3_level.py` with `--no-texture`. In this mode it exports only the original 128×128 walkability mask and does not decode or emit any texture pixels.
- Replaced the procedural-room/goblin diagnostic frame in `source_bundle/host/step189/main.cpp` with a first-person DDA raycaster driven by the original Crypt3 walkability grid:
  - spawn near the first point in `Crypt3.pth` (108.40, 69.70), facing toward the second route point;
  - Up/Down move forward/backward;
  - Left/Right turn the view;
  - movement is checked against the original grid's field0 walkability mask;
  - wall columns use flat RGB565 colors and inexpensive distance fog;
  - ceiling and floor are flat fills; no floor/ceiling/wall texture sampling is used;
  - Escape/Backspace exits.
- Updated `.github/workflows/step189-dungeon-scene.yml` to export the Crypt3 grid in texture-free mode before the ARMv5 build. The existing prop exporter still runs and produces the original static prop geometry/placement data for the next integration pass.
- Source commits:
  - texture-free grid exporter: `45cd4e075cb8377fa0b6df581c3c79aa85e590ad`
  - omit zero-length texture array: `f28d62fe69804358e6a8c938791206471a23fe97`
  - first-person Crypt3 renderer: `c42aff71c1ef6ac2c8916bd155fd0074827d56a8`
  - workflow integration: `7ee74cb7ffb1c3ffd30721f7cc112e1ee895eac9`
- ARMv5/SIS workflow run triggered on the final workflow commit: `48503682193`.
  - At log time: build job was still in progress; compilation, SIS packaging, and release are not yet verified.
- Important limitation: this first pass renders the original grid as flat-color walls; it does not yet draw the extracted 3D prop meshes or reconstruct the original polygonal ceiling/floor. The prop data is exported but not yet integrated into the renderer.
- Physical Nokia N95 validation is pending. CI success, if achieved, will not prove correct spawn orientation, collision feel, key handling, or acceptable FPS on-device.
- Next: verify run `48503682193`; fix any build issues; then integrate nearby original static prop meshes with camera-distance culling before declaring the Crypt3 test scene ready.


### Crypt3 raycaster build checkpoint

- The first workflow attempt `48503682193` stopped during export because it still copied the now-unused goblin `model_data.h` from a stale Step165 path. This was a workflow-only error; no compiler failure occurred.
- Removed the obsolete goblin-model copy from the Crypt3 workflow.
- Corrected workflow run `48503802779`:
  - texture-free Crypt3 grid export: **success**;
  - static Crypt3 prop extraction: **success** (7 mesh records / 20 placements);
  - ARMv5 E32 compile and UID validation: **success**;
  - E32 intermediate release publication: **success**;
  - Windows S60 FP1 SIS packaging: still in progress at this checkpoint.
- The current renderer is a first-person raycaster using Crypt3's original walkability mask, flat-color wall columns, flat ceiling/floor fills, D-pad movement/turning, collision and distance fog.
- The extracted prop meshes are not yet drawn by this raycaster. Do not treat the current E32 build as the complete requested test scene until the prop rendering pass is integrated.


## 2026-12-10 — Static Crypt3 prop rendering pass

- Added the generated crypt3_prop_data.h to the native scene build via matching local C++ data structures.
- Added first-pass static prop projection and flat-color triangle rasterization:
  - original model geometry is transformed by the entity placement coordinates;
  - camera-space projection uses the same first-person direction as the grid raycaster;
  - static objects are culled beyond 9 map units and behind the camera;
  - raycaster wall distance is retained per screen column so props behind walls are rejected;
  - props are sorted far-to-near to reduce overlap artifacts.
- This pass deliberately does not sample prop textures. It keeps the scene lightweight and avoids adding the texture mapper's CPU cost while the N95 frame rate is being established.
- The model/placement exporter supplies 7 meshes and 20 placements. Confirmed model families: barrel, closed chest, brazier, urn, iron maiden, crate, and the aletap object (its exact in-game identity is not inferred from the filename).
- Fixed SIS publication naming: the workflow now hashes and publishes the actual ShadowkeyCrypt3-<run>.sis filename. The prior run 48503802779 compiled and created the SIS, but release publication failed because the workflow looked for a stale ShadowkeyStep201-... filename.
- Source commits:
  - prop rendering: 2dac5c121f22276b03b56266efa301ff51a0cd28
  - SIS filename / workflow title fix: 75952622e3f2a0f20a1bbce7f3aa1710df51ceb9
- New ARMv5 build workflow run: 48504757342; status pending at checkpoint.
- Caveat: entity yaw convention and exact placement-axis/origin calibration remain provisional. Device-side visual verification is required; this build is a test of the rendering path, not a claim that every object will already align perfectly with the original level.


## 2026-12-10 — Crypt3 textured payload and installer recovery

- User reported that the Crypt3 SIS did not install and explicitly rejected another flat-color-only test.
- Enabled the original Crypt3 wall-atlas export in the native build (removed the `--no-texture` flag).
- Replaced flat-color wall rendering with sampling from the exported 64x64 Crypt3 palette atlas.
- Replaced flat-color prop triangles with perspective-correct sampling of each source model's embedded RGB444 texture, including the source transparent-color key.
- Floor and ceiling remain flat; the user had previously approved omitting their textures for N95 performance.
- Changed the application UID3 from `0xE000BF08` to fresh `0xE000BF09` consistently in CMake, registration resource and SIS package header, to avoid a possible collision with an earlier partial install.
- Source commits: workflow `5bd48647394fd975f30d06569861876c8150d252`; renderer `161ec7a84f8beec62e3dc95c0c507be84ac0fcb1`.
- Build/SIS and on-device installation validation: pending.
- Important: this stage includes actual wall and static-prop texture pixels in the executable payload; it is still not the complete Shadowkey resource set (NPCs, animation sets, sounds, music, and other levels are not included).
- Next: verify ARMv5 compilation, inspect SIS size and release asset, then have the user test installation and textured rendering on the N95.


### Textured Crypt3 SIS built and published

- Final workflow run `48507669094` completed successfully; ARMv5 E32 compile and S60 FP1 SIS packaging succeeded.
- Fresh application UID3: `0xE000BF09`.
- Verified release tag: `shadowkey-crypt3-firstperson-sis-48507669094`.
- Verified SIS asset: `ShadowkeyCrypt3-48507669094.sis` (52,964 bytes).
- Direct download: https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-crypt3-firstperson-sis-48507669094/ShadowkeyCrypt3-48507669094.sis
- SHA-256: `43da5677ee36b210681a1e3e51c41193ea1a86900d00b596b0a8d443231840e1`.
- Build and publication are verified. The user's previous installation failure is not proven resolved until this fresh-UID SIS is installed on the physical N95.
- This build embeds Crypt3's exported 64x64 wall atlas and the seven static prop model textures; floor and ceiling remain flat. NPC models, animations, audio and other levels are not included.
- Next: user tests installation and confirms wall/prop texture appearance and frame rate on the Nokia N95.


## 2026-12-10 — Retry Crypt3 SIS after Symbian reports “update error”

- Device feedback: the SIS built in run 48507669094 failed during installation with Symbian's “error updating” message, despite the user not seeing an installed app.
- Working hypothesis: a failed prior SIS attempt may have left an installer registry entry, or Symbian is resolving the package as an upgrade. This is not yet proven.
- Changed the executable UID3, registration resource UID3, and SIS package UID consistently from 0xE000BF09 to a new value, 0xE000BF0A. This forces Symbian to treat the retry as a distinct application package.
- Updated release notes to correctly state that walls are textured.
- Commit: 3d5986bc04df5a9b53f94b5e0b26e293af9b6347.
- GitHub Actions run: 48508427297 — build-e32 and package-sis both completed successfully.
- Published release: shadowkey-crypt3-firstperson-sis-48508427297.
- SIS: ShadowkeyCrypt3-48508427297.sis (52,960 bytes).
- SHA-256: 2FD5BB71301B9E19057FF76324748D28EEBCB6B37601335DD1AF05C2CC7829AB.
- Download: https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-crypt3-firstperson-sis-48508427297/ShadowkeyCrypt3-48508427297.sis
- Device installation remains unverified. Next action: user tests this distinct-UID SIS. If it still reports an update error, request the exact on-screen message/screenshot and investigate package registry/version/signature behavior rather than incrementing UIDs blindly.


## 2026-12-10 — Unique executable paths for Crypt3 SIS retry

- User confirmed the only installation diagnostic is the generic Symbian message “Ошибка при обновлении”; no code or additional detail is displayed.
- The prior retry changed UID3 but retained the same executable filename and registration resource path. A file-path ownership conflict with a remnant of an earlier package is a plausible hypothesis, not a confirmed diagnosis.
- Changed UID3 to 0xE000BF0B and renamed the executable/application registration from ShadowkeyStep189Scene to ShadowkeyCrypt3Explorer, including the SIS target paths. This makes both package identity and installed file paths distinct.
- Commits: ab6360bf2acbe7eb629e6b3d9f43c101606f80d9; 3b665fcb336fd05cdbe8b7361a4d67b559251c0d; ad5e060cd839c225353d68163699b3a19010aede; da2a2b44f639b7cd75813f7c6be0349785f595d3.
- GitHub Actions run 48510972512: build-e32 and package-sis both succeeded.
- Release: shadowkey-crypt3-firstperson-sis-48510972512.
- Asset: ShadowkeyCrypt3-48510972512.sis, 52,956 bytes.
- SHA-256: 62E40AD42A22B4ADDB3EF2EF1F4DCF4AC00A5B22144669EEAF4A747309FB6F13.
- Download: https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-crypt3-firstperson-sis-48510972512/ShadowkeyCrypt3-48510972512.sis
- Physical installation is still unverified. If this also fails, stop changing UIDs blindly; inspect the SIS package structure/signing/capabilities and Symbian package-manager logs or test a minimal known-good SIS against this device.


## 2026-12-10 — Crypt3 prop orientation, close-range projection, and controls

- Device feedback on SIS 48510972512: installation and scene rendering succeeded. User reported reversed left/right turning; FPS drops when looking at barrel/iron maiden; chest/crate disappear when viewed head-on/approached; iron maiden and barrels appear lying on the floor. User also got lost in the dungeon and did not find other props.
- Inspected `source_bundle/host/step189/main.cpp` and `tools/export_native_crypt3_props.py`. Confirmed left/right rotation sign was opposite the intended control mapping. Confirmed prop projection clamps vertices in front of camera plane to an artificial near depth (0.18), which can create enormous projected triangles and excessive per-pixel raster work; this also causes unstable close-up behavior.
- Changed left/right rotation sign. Changed prop local-axis mapping to treat model Y as vertical and X/Z as the horizontal plane (working hypothesis based on the sideways-looking props; device validation required). Added conservative triangle rejection if any vertex is closer than 0.28 to the camera to prevent near-plane projection blow-up. This is a temporary safety measure, not full polygon near-plane clipping; close-up portions may be omitted.
- Commit: d715afb8cf95fb05cd556948194e023afdfb65d2.
- GitHub Actions run 48521742549: build-e32 and package-sis both succeeded.
- Release: shadowkey-crypt3-firstperson-sis-48521742549.
- Asset: ShadowkeyCrypt3-48521742549.sis, 53,044 bytes.
- SHA-256: 102490ADB416DB82EA66795BB990EE9E8A9726520F454A706B8771C5A3C8FCFB.
- Download: https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-crypt3-firstperson-sis-48521742549/ShadowkeyCrypt3-48521742549.sis
- Device verification pending. Next test: confirm left/right, prop upright orientation, head-on visibility, and FPS near props. Do not claim the performance issue is fully solved; the change removes a major near-plane worst case but the per-pixel floating-point rasterizer remains expensive.


## 2026-12-10 — Add bright-green FPS overlay

- User confirmed left/right controls now behave correctly and requested an FPS counter in a screen corner, using bright-green digits.
- Added a compact pixel-font overlay in the upper-left corner: green “FPS” label and numeric value, updated over a one-second measurement window from completed render cycles. Overlay is drawn after the world and props so it remains visible.
- Commit: d539e50f97303cc0ce7d16f21259a4d950d0df10.
- GitHub Actions run 48523665867: ARMv5 build and SIS packaging succeeded.
- Release: shadowkey-crypt3-firstperson-sis-48523665867.
- Asset: ShadowkeyCrypt3-48523665867.sis, 53,892 bytes.
- SHA-256: 90B982A8D5AA9B1BA5B6CA8F5EC9D0ECC61B84A129D8579FA7850856DA073A84.
- Download: https://github.com/Shakalx3/Shadowkey/releases/download/shadowkey-crypt3-firstperson-sis-48523665867/ShadowkeyCrypt3-48523665867.sis
- Device rendering of the overlay is pending user test; build success is not device verification.


## Step207 — Proper near-plane clipping for Crypt3 props (2026-12-10)

- Device test of FPS-overlay build 48523665867: ordinary dungeon movement measured about 11–12 FPS. Large cask, other large barrels, chest/crate and iron maiden caused severe drops (roughly 2–5 FPS). Large cask and crate disappear when viewed head-on; two small barrels remain visible, though their yaw may be hard to judge because they are symmetric. Iron maiden remains visible but appears to rotate about 90 degrees when viewed directly.
- Replaced the previous all-or-nothing triangle rejection for vertices closer than 0.28 units with actual triangle clipping against a 0.28-unit camera near plane. Intersections now interpolate camera-space lateral/vertical/depth and UV coordinates, then triangulate the clipped polygon. This should preserve visible portions of near-crossing chest/cask geometry instead of dropping the entire triangle and avoids the artificial projection-depth clamp.
- This is a focused correctness fix, not yet a complete performance optimization. The per-pixel floating-point rasterizer remains expensive; the next device test will establish whether clipping improves visibility and whether the FPS behavior changes. The small-barrel and iron-maiden yaw observations remain diagnostic targets; no yaw convention change is made in this build.
- Source commit: 9ce7d3ef9936583f86b4b10a968aa26b405e6765.
- Build workflow: `.github/workflows/step189-dungeon-scene.yml` is configured for pushes to `main` touching this source; SIS build and device validation pending.
