#!/usr/bin/env python3
"""Procedurally build a low-poly Atlas-inspired BattleMech and export binary STL.

The web reference is used for broad design cues only: skull-like head,
wide armored shoulders, missile pod, heavy torso, oversized forearms and legs.
This is an original, printable blockout mesh, not a conversion of the artwork.
"""
from pathlib import Path
import math
import trimesh

parts = []

def box(name, center, extents, bevel=0.0):
    m = trimesh.creation.box(extents=extents)
    m.apply_translation(center)
    parts.append((name, m))

def cyl(name, center, radius, height, axis=(0, 0, 1), sections=12):
    m = trimesh.creation.cylinder(radius=radius, height=height, sections=sections)
    m.apply_transform(trimesh.geometry.align_vectors([0, 0, 1], axis))
    m.apply_translation(center)
    parts.append((name, m))

def ico(name, center, scale, subdivisions=1):
    m = trimesh.creation.icosphere(subdivisions=subdivisions, radius=1)
    m.apply_scale(scale)
    m.apply_translation(center)
    parts.append((name, m))

# Coordinate system: X left/right, Y front/back (front is -Y), Z vertical.
# Feet and legs
for s in (-1, 1):
    box("foot", (s*0.78, -0.22, 0.34), (0.92, 1.30, 0.62))
    box("ankle", (s*0.78, 0.02, 0.78), (0.54, 0.58, 0.48))
    box("shin_outer", (s*0.78, 0.06, 1.52), (0.78, 0.86, 1.12))
    box("shin_front_plate", (s*0.78, -0.42, 1.58), (0.66, 0.18, 0.82))
    cyl("knee_joint", (s*0.78, -0.06, 2.20), 0.34, 0.28, axis=(0,1,0))
    box("thigh", (s*0.78, 0.08, 2.78), (0.92, 0.92, 1.12))
    box("thigh_front_armor", (s*0.78, -0.43, 2.82), (0.82, 0.16, 0.72))
    # angular hip guards
    box("hip_flare", (s*0.88, -0.02, 3.48), (0.90, 0.92, 0.55))

# Pelvis and waist
box("pelvis_core", (0, 0.02, 3.55), (1.72, 1.05, 0.68))
box("belt_front", (0, -0.57, 3.62), (1.78, 0.18, 0.36))
box("abdomen", (0, 0.04, 4.12), (1.42, 0.94, 0.72))
box("abdomen_front", (0, -0.48, 4.16), (1.34, 0.18, 0.58))

# Broad torso, layered chest plates
box("torso_core", (0, 0.02, 5.18), (2.65, 1.32, 1.65))
box("chest_center", (0, -0.72, 5.25), (1.22, 0.28, 0.88))
for s in (-1, 1):
    box("pectoral_armor", (s*0.82, -0.68, 5.40), (0.82, 0.30, 0.90))
    box("lower_rib_plate", (s*0.68, -0.66, 4.78), (0.76, 0.22, 0.48))
    # Shoulder assemblies: massive angular blocks and caps
    ico("shoulder_cap", (s*1.72, 0.00, 6.05), (0.88, 0.80, 0.88), 1)
    box("shoulder_front", (s*1.70, -0.54, 5.90), (1.05, 0.35, 0.82))
    box("upper_arm", (s*1.88, 0.02, 4.95), (0.82, 0.92, 1.18))
    box("upper_arm_front", (s*1.88, -0.50, 4.98), (0.74, 0.18, 0.88))
    cyl("elbow_joint", (s*1.88, 0.02, 4.30), 0.32, 0.36, axis=(0,1,0))
    box("forearm", (s*1.92, -0.02, 3.78), (0.96, 1.02, 1.12))
    box("forearm_outer", (s*2.35, -0.03, 3.78), (0.20, 0.90, 0.90))
    # Fists: palm block plus knuckle row
    box("fist_palm", (s*1.92, -0.18, 3.08), (0.82, 0.78, 0.60))
    for k in range(4):
        box("knuckle", (s*(1.62 + 0.20*k), -0.60, 3.20), (0.16, 0.18, 0.22))

# Head: compact death's-head silhouette with brow, cheek plates and dark eye sockets
box("neck", (0, 0.05, 6.10), (0.82, 0.70, 0.42))
ico("skull_cranium", (0, -0.03, 6.72), (0.70, 0.58, 0.72), 2)
box("skull_brow", (0, -0.53, 6.82), (1.10, 0.18, 0.26))
for s in (-1, 1):
    ico("cheek_guard", (s*0.40, -0.40, 6.42), (0.32, 0.28, 0.42), 1)
    # eye recesses are represented by dark inset geometry volumes
    box("eye_socket", (s*0.22, -0.635, 6.78), (0.18, 0.06, 0.13))
box("nose_bridge", (0, -0.66, 6.61), (0.18, 0.16, 0.34))
box("jaw", (0, -0.45, 6.30), (0.52, 0.25, 0.22))
box("chin", (0, -0.48, 6.18), (0.34, 0.22, 0.16))
# Antennae
for s in (-1, 1):
    cyl("antenna", (s*0.48, 0.08, 7.40), 0.045, 0.62, sections=8)

# Missile launcher on left torso/shoulder: rectangular pod with 6 visible launch tubes
box("missile_pod", (-1.10, -0.78, 5.55), (0.70, 0.46, 1.12))
for row in range(3):
    for col in range(2):
        cyl("missile_tube", (-1.29 + col*0.38, -1.035, 5.90-row*0.34),
            0.105, 0.08, axis=(0,1,0), sections=12)

# Right-side autocannon barrel and receiver
box("autocannon_receiver", (1.08, -0.82, 5.02), (0.62, 0.54, 0.48))
cyl("autocannon_barrel", (1.08, -1.27, 5.02), 0.22, 0.82, axis=(0,1,0), sections=16)
cyl("barrel_muzzle", (1.08, -1.70, 5.02), 0.27, 0.16, axis=(0,1,0), sections=16)

# Secondary chest/shoulder circular details and armor bolts
for s in (-1, 1):
    cyl("shoulder_disc", (s*1.73, -0.76, 6.00), 0.22, 0.10, axis=(0,1,0), sections=16)
    for z in (5.55, 5.25, 4.95):
        cyl("chest_bolt", (s*0.83, -0.86, z), 0.055, 0.05, axis=(0,1,0), sections=8)

# Combine as a single triangle soup STL; retain intersecting armor volumes for
# clear silhouette and robustness of the low-poly blockout.
meshes = [m for _, m in parts]
combined = trimesh.util.concatenate(meshes)
combined.remove_unreferenced_vertices()
combined.export("dist/atlas_battletech_inspired.stl")
print(f"Exported Atlas-inspired STL: {len(combined.vertices)} vertices, {len(combined.faces)} triangles, {len(parts)} components")
print(f"Bounds (mm-like units): {combined.bounds.tolist()}")
