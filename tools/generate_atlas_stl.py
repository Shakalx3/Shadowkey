#!/usr/bin/env python3
"""Atlas-inspired BattleMech V2: more faithful silhouette and layered hard-surface detail."""
from pathlib import Path
import math
import trimesh

OUT = Path("dist/atlas_battletech_inspired.stl")
parts = []

def add(name, mesh):
    mesh.metadata["name"] = name
    parts.append(mesh)

def box(name, c, e):
    m = trimesh.creation.box(extents=e)
    m.apply_translation(c)
    add(name, m)

def cyl(name, c, r, h, axis=(0, 0, 1), n=16):
    m = trimesh.creation.cylinder(radius=r, height=h, sections=n)
    m.apply_transform(trimesh.geometry.align_vectors([0, 0, 1], axis))
    m.apply_translation(c)
    add(name, m)

def ico(name, c, scale, sub=1):
    m = trimesh.creation.icosphere(subdivisions=sub, radius=1)
    m.apply_scale(scale)
    m.apply_translation(c)
    add(name, m)

def armor(name, c, size, taper=0.72, bevel_shift=0.12):
    """Eight-vertex chamfered armor shell, front is -Y."""
    x, y, z = c
    w, d, h = size
    # Broad lower edge, narrower upper edge; clipped front corners.
    v = [
        [x-w/2, y-d/2+bevel_shift, z-h/2], [x+w/2, y-d/2+bevel_shift, z-h/2],
        [x+w/2, y+d/2, z-h/2], [x-w/2, y+d/2, z-h/2],
        [x-w*taper/2, y-d/2, z+h/2], [x+w*taper/2, y-d/2, z+h/2],
        [x+w*taper/2, y+d/2, z+h/2], [x-w*taper/2, y+d/2, z+h/2],
    ]
    f = [[0,2,1],[0,3,2],[4,5,6],[4,6,7],[0,1,5],[0,5,4],
         [1,2,6],[1,6,5],[2,3,7],[2,7,6],[3,0,4],[3,4,7]]
    add(name, trimesh.Trimesh(vertices=v, faces=f, process=True))

def joint(name, c, r):
    ico(name, c, (r, r, r), 2)
    cyl(name+"_axle", c, r*0.72, r*1.9, axis=(0,1,0), n=16)

# Atlas proportions: broad, hunched upper body; compact head; heavy legs.
# Legs with outward-splayed stance and layered front/side armor.
for s in (-1, 1):
    x = s * 0.88
    box("oversized_foot", (x, -0.30, 0.32), (1.12, 1.62, 0.58))
    armor("toe_armour", (x, -0.91, 0.42), (0.96, 0.46, 0.34), 0.84)
    box("heel_block", (x, 0.48, 0.42), (0.78, 0.50, 0.48))
    joint("ankle", (x, 0.02, 0.78), 0.28)
    armor("massive_shin", (x, 0.02, 1.48), (0.94, 1.02, 1.25), 0.82)
    armor("shin_front_guard", (x, -0.53, 1.52), (0.82, 0.20, 0.86), 0.78)
    box("shin_outer_ridge", (x+s*0.48, -0.02, 1.55), (0.18, 0.78, 0.94))
    joint("knee", (x, -0.03, 2.18), 0.36)
    armor("thigh", (x, 0.10, 2.78), (1.02, 1.08, 1.18), 0.86)
    armor("thigh_front", (x, -0.49, 2.83), (0.84, 0.22, 0.74), 0.82)
    box("hip_flare", (s*1.03, -0.03, 3.48), (0.94, 1.04, 0.58))

# Pelvis, waist and exposed mechanical midsection.
armor("pelvis_shell", (0, 0.03, 3.56), (1.95, 1.20, 0.76), 0.82)
box("front_belt", (0, -0.61, 3.62), (1.70, 0.20, 0.30))
for s in (-1, 1):
    box("hip_piston", (s*0.55, -0.45, 4.00), (0.16, 0.18, 0.55))
box("waist_core", (0, 0.05, 4.10), (1.38, 0.94, 0.72))
box("abdomen_rib", (0, -0.48, 4.18), (1.22, 0.18, 0.52))

# Main torso: sloped chest, massive pectoral plates and central glacis.
armor("torso_hull", (0, 0.05, 5.18), (2.92, 1.55, 1.82), 0.90, 0.20)
armor("central_chest_plate", (0, -0.78, 5.34), (1.36, 0.30, 1.02), 0.82)
for s in (-1, 1):
    armor("pectoral_plate", (s*0.88, -0.70, 5.50), (0.92, 0.34, 0.92), 0.78)
    box("rib_vent_bank", (s*0.73, -0.82, 4.86), (0.50, 0.10, 0.30))
    for k in range(4):
        box("vent_slit", (s*(0.58+0.10*k), -0.89, 4.86), (0.045, 0.035, 0.20))

# Shoulder silhouette: Atlas has huge, high-set armored shoulders.
for s in (-1, 1):
    armor("shoulder_pauldron", (s*1.82, 0.00, 6.05), (1.36, 1.30, 1.22), 0.76, 0.22)
    armor("shoulder_front_cheek", (s*1.82, -0.69, 5.98), (1.10, 0.24, 0.74), 0.74)
    cyl("shoulder_roundel", (s*1.82, -0.84, 6.12), 0.28, 0.10, axis=(0,1,0), n=20)
    # Arm mass is deliberately blocky and hangs low.
    joint("shoulder_joint", (s*1.90, 0.00, 5.15), 0.42)
    armor("upper_arm", (s*1.98, 0.00, 4.72), (0.96, 1.08, 1.16), 0.82)
    box("upper_arm_outer", (s*2.47, 0.02, 4.72), (0.22, 0.88, 0.90))
    joint("elbow", (s*1.99, -0.02, 4.13), 0.34)
    armor("oversized_forearm", (s*2.02, -0.10, 3.63), (1.12, 1.22, 1.12), 0.78)
    box("forearm_outer_ridge", (s*2.58, -0.10, 3.64), (0.18, 0.90, 0.88))
    # Fingerless industrial fist with four knuckle blocks.
    box("fist", (s*2.02, -0.25, 2.94), (0.92, 0.88, 0.58))
    for k in range(4):
        box("fist_knuckle", (s*(1.70+0.21*k), -0.72, 3.04), (0.17, 0.16, 0.20))

# Distinctive skull cockpit: deep-set eyes, angular brow, nasal ridge and jaw.
box("neck_mount", (0, 0.04, 6.20), (0.82, 0.72, 0.42))
ico("skull_dome", (0, -0.06, 6.78), (0.68, 0.58, 0.68), 2)
armor("heavy_brow", (0, -0.54, 6.91), (1.08, 0.24, 0.28), 0.80)
for s in (-1, 1):
    armor("skull_cheek", (s*0.37, -0.43, 6.55), (0.42, 0.34, 0.52), 0.72)
    box("eye_shadow_recess", (s*0.22, -0.685, 6.82), (0.22, 0.055, 0.15))
    box("optic_glass", (s*0.22, -0.72, 6.82), (0.12, 0.025, 0.055))
box("nasal_bridge", (0, -0.69, 6.68), (0.18, 0.18, 0.36))
armor("jaw_guard", (0, -0.50, 6.39), (0.62, 0.30, 0.30), 0.74)
box("mouth_grille", (0, -0.67, 6.38), (0.34, 0.035, 0.10))
for s in (-1, 1):
    cyl("head_sensor", (s*0.52, -0.04, 6.92), 0.075, 0.32, axis=(0,0,1), n=10)

# Left shoulder missile rack: six deep tubes with raised armored rim.
armor("left_missile_housing", (-1.24, -0.77, 5.73), (0.82, 0.56, 1.20), 0.86)
for row in range(3):
    for col in range(2):
        x = -1.48 + col*0.40
        z = 6.08 - row*0.34
        cyl("missile_launch_tube", (x, -1.09, z), 0.125, 0.12, axis=(0,1,0), n=16)
        cyl("missile_inner_bore", (x, -1.16, z), 0.073, 0.025, axis=(0,1,0), n=12)

# Right torso autocannon, with stepped receiver, barrel and muzzle brake.
box("autocannon_mount", (1.13, -0.83, 5.08), (0.72, 0.58, 0.58))
box("autocannon_receiver", (1.13, -1.10, 5.08), (0.52, 0.38, 0.42))
cyl("autocannon_barrel", (1.13, -1.48, 5.08), 0.205, 0.78, axis=(0,1,0), n=20)
cyl("muzzle_brake", (1.13, -1.88, 5.08), 0.27, 0.20, axis=(0,1,0), n=20)
for s in (-1, 1):
    box("muzzle_slot", (1.13+s*0.12, -1.995, 5.08), (0.055, 0.025, 0.11))

# Small hard-surface details: bolts, service hatches, pistons and vents.
for s in (-1, 1):
    for z in (5.70, 5.38, 5.06):
        cyl("chest_bolt", (s*0.88, -0.91, z), 0.055, 0.06, axis=(0,1,0), n=10)
    box("shoulder_service_panel", (s*1.82, -0.84, 5.72), (0.42, 0.08, 0.20))
    for k in range(3):
        box("panel_groove", (s*(1.70+0.12*k), -0.89, 5.72), (0.035, 0.025, 0.13))
box("sternum_emblem_plate", (0, -0.96, 5.43), (0.34, 0.08, 0.38))
for s in (-1, 1):
    cyl("hip_hydraulic", (s*0.60, 0.20, 3.98), 0.10, 0.50, axis=(0,0,1), n=10)

mesh = trimesh.util.concatenate(parts)
mesh.remove_unreferenced_vertices()
OUT.parent.mkdir(parents=True, exist_ok=True)
mesh.export(OUT)
print(f"Exported Atlas V2 STL: {len(mesh.vertices)} vertices, {len(mesh.faces)} triangles, {len(parts)} components")
print(f"Bounds: {mesh.bounds.tolist()}")
print(f"Watertight: {mesh.is_watertight}")
