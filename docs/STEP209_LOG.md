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
- Follow-up correction: Step209 also left the per-vertex camera transform using `p.y` for horizontal depth (`vy=(p.y+ry)-posY`) even though sorting and center-depth used `p.z`. This meant props were sorted at one world position but their vertices projected from another. Corrected it to `vy=(p.z+ry)-posY` in the follow-up source commit.
- Build and SIS publication for this follow-up: pending.
- Nokia N95 test: pending.
- Expected diagnostic: props should now be projected using the same X/Z ground plane used by sorting and center-depth, with entity Y treated as vertical. Device validation is required.


## Step210 — prop placement marker diagnostic

- Restored the pre-Step209 / Step208 world-placement convention for the diagnostic: entity X/Y are treated as the horizontal map plane; entity Z is treated as vertical.
- Replaced textured 3D prop mesh rendering with bright screen-space diamond markers at each prop entity origin. Colors alternate magenta, cyan, and yellow, with a white center pixel.
- Marker rendering intentionally ignores wall-depth occlusion and is drawn after the wall pass, so markers should remain visible even when their positions fall behind walls.
- The diagnostic uses the original entity placements and does not alter coordinates, yaw, mesh data, or player movement.
- Device test should reveal whether the original placement convention returns the previously visible barrel marker and where the other prop origins project.
- Build and SIS validation: pending.
