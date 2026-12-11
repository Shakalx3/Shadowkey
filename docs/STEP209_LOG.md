# Shadowkey Step209 — Crypt3 prop coordinate-axis correction

Date: 2026-12-11

## Evidence and change

- Inspected the current Step189 renderer and the Crypt3 prop exporter.
- The exporter preserves entity position fields in their original order as `x, y, z` from the 72-byte `Crypt3.ent` records.
- The renderer treats model-local `src.y` as vertical and rotates the model in its local X/Z plane. However, the world placement code previously used entity `p.y` as the horizontal depth coordinate and `p.z` as the vertical offset.
- This mixed coordinate conventions: the model's vertical axis was Y, while the entity's vertical axis was treated as Z.
- Corrected prop placement to use entity X/Z as the horizontal map plane and entity Y as vertical:
  - horizontal depth: `dy = p.z - posY`
  - vertical position: `camera[v].vertical = ly + p.y - 1.35`
- No per-object offsets or yaw changes were guessed. Wall-depth diagnostic bypass remains in place for this build so wall occlusion does not mask the placement test.
- FPS overlay, camera controls, wall renderer, model meshes, textures, and near-plane clipping are otherwise unchanged.

## Source

- File: `source_bundle/host/step189/main.cpp`
- Commit: `61969e80899d1b6c59ca39ee95aa58dec2746896`
- Commit URL: https://github.com/Shakalx3/Shadowkey/commit/61969e80899d1b6c59ca39ee95aa58dec2746896

## Build and device validation

- GitHub Actions workflow: `.github/workflows/step189-dungeon-scene.yml`
- Build and SIS publication: pending.
- Nokia N95 test: pending.
- Expected diagnostic: props should now occupy positions consistent with the engine's Y-up model coordinates and X/Z ground plane. This is a coordinate-convention hypothesis supported by the mismatch in the renderer; device validation is required.
