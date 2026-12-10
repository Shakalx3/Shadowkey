# Shadowkey Engine — Development Roadmap

Target device: Nokia N95 8GB RM-320, Symbian S60 3rd Edition FP1, ARMv5, 128 MB RAM.

The project has two compatible goals:
1. Reconstruct enough of the original Shadowkey runtime to load and execute the original game data.
2. Keep the renderer, asset pipeline, audio and platform layer reusable for an original game if full compatibility proves impractical.

Status legend: DONE = confirmed by build/device test; PARTIAL = prototype exists but is not fully validated; IN PROGRESS = active implementation/diagnosis; TODO = not implemented.

## 0. Platform foundation

| Task | Status | Evidence / notes |
|---|---|---|
| Symbian S60 FP1 ARMv5 build pipeline | DONE | E32/SIS builds produced and installed on RM-320. |
| Window Server application and event loop | DONE | Multiple device-tested GDI diagnostic builds. |
| Portrait UI and directional/center input | DONE | Step169/178/179 baseline; directional controls work on device. |
| Repeatable SIS packaging and release workflow | DONE | Versioned SIS assets published and verified. |
| Memory/performance budget for 128 MB device | TODO | Establish profiling and per-subsystem budgets. |

## 1. Original asset pipeline

| Task | Status | Evidence / notes |
|---|---|---|
| Locate and parse original model records | DONE | Goblin, wolf and zombie records identified. |
| Extract triangle geometry and face indices | DONE | Coherent models rendered on N95. |
| Decode UV coordinates (little-endian 8.8) | DONE | Used by validated textured renderer. |
| Decode RGB444 textures | DONE | Goblin and wolf texture paths validated on device. |
| Textured polygon rendering in software/GDI viewer | DONE | Textured goblin/wolf displayed on physical N95. |
| Export embedded geometry pose frames | DONE | Goblin: 100 poses × 128 vertices; wolf: 70; zombie: 157. |
| General-purpose runtime asset loader | TODO | Convert extraction scripts to reusable runtime loader/data format. |
| General materials, transparency and texture cache | PARTIAL | Basic textured triangle path exists; full material semantics unknown. |
| Original sound extraction/decoding | TODO | Identify formats, codecs, banks and playback metadata. |
| Level/world resource extraction | TODO | Locate and map level geometry, object placement and portals. |

## 2. Graphics subsystem — immediate priority

### EGL / OpenGL ES bring-up

| Task | Status | Evidence / notes |
|---|---|---|
| Link/import confirmed EGL subset from S60 `libgles_cm.dll` | DONE | EGL imports used by Step183 are confirmed on the physical RM-320. Static GLES function imports are not yet validated. |
| `eglGetDisplay(EGL_DEFAULT_DISPLAY)` | DONE | Confirmed on RM-320 in Step178. |
| `eglInitialize` | DONE | Confirmed on RM-320 in Step178. |
| `eglChooseConfig` | DONE | Center indicator turned green on RM-320 in Step178. |
| `eglCreateWindowSurface` with Symbian `RWindow` | IN PROGRESS | Step179/180 crashed on the native-window path; pbuffer path now isolates EGL core. |
| `eglCreatePbufferSurface` | DONE | Step183 reached yellow on the N95, confirming a 128×128 pbuffer was created. |\n| `eglCreateContext` | DONE | Step183 reached blue on the N95. |
| `eglMakeCurrent` | DONE | Step183 reached purple on the N95; make-current succeeded for the pbuffer context. |
| Isolate each EGL call with separate input | DONE | Step183 separates display/config, pbuffer, context and make-current into four keypresses. |
| Confirm EGL native-window handle type/ownership | TODO | Verify Symbian EGL contract; do not assume `&RWindow` is correct. |
| Dynamically load `libgles_cm.dll` and resolve GLES exports | IN PROGRESS | Step185 built successfully; physical-device test pending. It resolves ordinals 117, 118, 142, 146, 162, 194, 243, 449 and 556 one at a time without calling them. |
| Clear screen through GLES | TODO | First GL call after a dynamically resolved function pointer is verified. |
| Draw a textured triangle | TODO | Validate texture upload, filtering and pixel format. |
| Render extracted goblin model through GLES | TODO | Move validated mesh/UV/texture data to GPU buffers. |
| Depth testing, culling, blending and viewport | TODO | Establish correct state and coordinate conventions. |
| Camera and perspective projection | TODO | Required for a navigable 3D scene. |
| Lighting/material pipeline | TODO | Begin with one directional light and simple material. |
| Frame pacing and GPU/CPU profiling | TODO | Compare software rasterizer and GLES on device. |

### Graphics milestone order

1. Complete Step180 and identify the first failing EGL transition.
2. Correct native-window integration and independently verify surface, context and make-current.
3. Dynamically load the GLES library and verify required exports on the device.
4. Call one harmless GLES function, then clear the pbuffer.
5. Draw a triangle and confirm it is rendered through GLES.
6. Upload a texture and draw a textured triangle.
7. Render the validated goblin mesh through GLES.
8. Add camera, depth, culling, lighting and animation.

EGL initialization alone does not prove hardware acceleration. Mark it achieved only after GLES rendering succeeds on the physical N95.

## 3. Animation and scene runtime

| Task | Status | Evidence / notes |
|---|---|---|
| Identify embedded pose frames in character models | DONE | Goblin/wolf/zombie pose blocks identified. |
| Basic sequential pose playback prototype | PARTIAL | Goblin viewer advances pose blocks on timer; quality/timing need device validation. |
| Determine clip boundaries, timing and looping | TODO | Do not assume all 100 poses are one clip. |
| Reusable animation player | TODO | Frame rate, clips, looping and transitions. |
| Determine whether skeletal animation is present | TODO | Inspect records before assuming a skeleton. |
| Scene graph and transforms | TODO | Parent/child transforms and object instances. |
| Collision and movement | TODO | Player/world collision, triggers and basic physics. |
| NPC update and navigation | TODO | Start with simple state machines and low CPU cost. |

## 4. Original game scripting and gameplay compatibility

| Task | Status | Evidence / notes |
|---|---|---|
| Inventory all script-related files | TODO | Identify containers, tables and references. |
| Determine script representation | TODO | Text, bytecode, token stream or command-table format. |
| Recover opcode/command identifiers | TODO | Build disassembler and annotated corpus. |
| Recover variables, types and event bindings | TODO | Map script state to objects and actors. |
| Implement script VM/interpreter | TODO | Incrementally support observed instructions. |
| Reproduce object interactions and triggers | TODO | Doors, pickups, switches, containers and NPC actions. |
| Dialogue, quests and mission state | TODO | Build on recovered script/event semantics. |
| Save/load original game state | TODO | Match persistence after formats are understood. |

## 5. Audio, UI and platform services

| Task | Status | Evidence / notes |
|---|---|---|
| Audio format and codec research | TODO | Inspect original audio resources. |
| Sound effects playback on Symbian | TODO | Low-latency, memory-conscious playback. |
| Music playback | TODO | Streaming where possible. |
| Reusable UI/widget layer | PARTIAL | GDI diagnostics and directional controls exist. |
| Inventory, status, dialogue and map screens | TODO | Implement after game data semantics are understood. |
| Input mapping/configurable controls | PARTIAL | Basic directional and center input works. |
| Save/load and recovery | TODO | Define robust versioned save format. |

## 6. First playable milestone

| Task | Status |
|---|---|
| Load a level or small reconstructed test scene | TODO |
| Render textured geometry through GLES | TODO |
| Move a player camera through the scene | TODO |
| Animate at least one NPC | TODO |
| Play at least one original sound | TODO |
| Interact with one object | TODO |
| Save and restore minimal game state | TODO |

## 7. Standalone game fallback

This path reuses all platform and engine work and does not require full Shadowkey script compatibility:
- Keep asset decoding, renderer, animation, audio, input and save systems modular.
- Build original gameplay systems, world data and scripts independently.
- Create a small original test level as soon as GLES rendering and camera are stable.

## Current next actions

1. Install the verified Step185 SIS on the Nokia N95 RM-320.
2. Press the center key once per stage: Step183 EGL stages 1–4, dynamic library load at stage 5, then one GLES export lookup per stage 6–14.
3. Report the last successful indicator color or the exact press that fails. Red indicates DLL load or export lookup failure; a crash is a separate result.
4. If all exports resolve, add a single GLES function call in a new isolated build before attempting drawing/readback.
