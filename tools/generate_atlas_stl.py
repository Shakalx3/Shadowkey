#!/usr/bin/env python3
"""Atlas AS7-D V3: silhouette-first, sculpted polygonal hard-surface model."""
from pathlib import Path
import math
import trimesh
import numpy as np

OUT = Path("dist/atlas_battletech_inspired.stl")
parts = []

def mesh_add(name, m):
    m.metadata["name"] = name
    parts.append(m)

def transform(m, center, rot=None):
    if rot is not None:
        m.apply_transform(trimesh.transformations.euler_matrix(*rot, axes="sxyz"))
    m.apply_translation(center)
    return m

def superellipsoid(name, center, scale, exponent=0.72, subdivisions=3, rot=None):
    # Rounded but deliberately angular armor volumes, not primitive boxes.
    m = trimesh.creation.icosphere(subdivisions=subdivisions, radius=1)
    v = m.vertices.copy()
    # Map sphere to a superellipsoid with squarer cross-sections.
    v = np.sign(v) * np.power(np.abs(v), exponent)
    v *= np.asarray(scale)
    m.vertices = v
    transform(m, center, rot)
    mesh_add(name, m)

def poly_prism(name, outline_xz, y_front, y_back, bevel=0.0):
    # Extruded polygonal armor plate, front-facing along -Y.
    n = len(outline_xz)
    verts = [[x, y_front, z] for x,z in outline_xz] + [[x, y_back, z] for x,z in outline_xz]
    faces = []
    for i in range(1,n-1):
        faces.append([0,i+1,i])
        faces.append([n,n+i,n+i+1])
    for i in range(n):
        j=(i+1)%n
        faces.extend([[i,j,n+j],[i,n+j,n+i]])
    m=trimesh.Trimesh(vertices=verts,faces=faces,process=True)
    mesh_add(name,m)

def cylinder(name, center, radius, length, axis=(0,1,0), sections=20):
    m=trimesh.creation.cylinder(radius=radius,height=length,sections=sections)
    m.apply_transform(trimesh.geometry.align_vectors([0,0,1],axis))
    m.apply_translation(center)
    mesh_add(name,m)

def plate(name, center, width, height, y, thickness=0.10, chamfer=0.16, angle=0):
    x,z=center
    pts=[(-width/2+chamfer,-height/2),(width/2-chamfer,-height/2),
         (width/2,-height/2+chamfer),(width/2,height/2-chamfer),
         (width/2-chamfer,height/2),(-width/2+chamfer,height/2),
         (-width/2,height/2-chamfer),(-width/2,-height/2+chamfer)]
    ca,sa=math.cos(angle),math.sin(angle)
    pts=[(x+u*ca-v*sa,z+u*sa+v*ca) for u,v in pts]
    poly_prism(name,pts,y-thickness/2,y+thickness/2)

# Overall height ~8.4 units. Atlas silhouette: huge shoulders, narrow skull,
# broad deep torso, short waist, heavy thighs/shins, oversized feet.
# Feet are splayed, broad at the toe and stepped at the heel.
for s in (-1,1):
    x=s*0.88
    superellipsoid("toe_mass",(x,-0.46,0.34),(0.76,0.94,0.34),0.58,2, (0,s*0.04,0))
    superellipsoid("instep",(x,0.16,0.55),(0.59,0.55,0.34),0.66,2)
    plate("toe_front_plate",(x,0.34),1.08,0.32,-1.13,0.12,0.18)
    # Shin tapers inward at ankle, broadens toward knee.
    superellipsoid("ankle_housing",(x,0.02,0.88),(0.39,0.48,0.42),0.62,2)
    superellipsoid("shin_shell",(x,0.04,1.66),(0.57,0.65,0.92),0.62,3)
    superellipsoid("shin_front_carapace",(x,-0.48,1.70),(0.48,0.24,0.72),0.58,2)
    plate("shin_center_panel",(x,1.72),0.56,0.78,-0.70,0.10,0.14)
    cylinder("ankle_pivot",(x,-0.05,1.02),0.22,0.82,(0,1,0),16)
    superellipsoid("knee_boss",(x,-0.04,2.52),(0.48,0.48,0.42),0.72,2)
    cylinder("knee_hub",(x,-0.48,2.52),0.22,0.12,(0,1,0),20)
    # Large thigh armor with sloped outside edge.
    superellipsoid("thigh_core",(x,0.10,3.20),(0.68,0.64,0.80),0.60,3)
    superellipsoid("thigh_front_plate",(x,-0.43,3.22),(0.58,0.26,0.62),0.58,2)
    plate("thigh_x_panel",(x,3.25),0.70,0.68,-0.70,0.08,0.12)
    # Outer hip flares create the unmistakable wide pelvis line.
    superellipsoid("hip_guard",(s*1.04,-0.02,4.05),(0.62,0.70,0.43),0.62,2)

# Pelvis and waist: compact gap between broad torso and thighs.
superellipsoid("pelvis",(0,0.08,4.02),(0.98,0.62,0.48),0.60,3)
plate("pelvis_front",(0,4.03),1.72,0.50,-0.58,0.14,0.20)
superellipsoid("waist_gimbal",(0,0.08,4.48),(0.60,0.50,0.42),0.70,2)
for s in (-1,1):
    cylinder("waist_piston",(s*0.48,-0.40,4.43),0.09,0.52,(0,0,1),12)

# Main hull is broad and deep, with a forward-sloped breastplate.
superellipsoid("torso_main",(0,0.03,5.55),(1.43,0.77,1.12),0.62,3)
superellipsoid("upper_chest",(0,-0.34,6.00),(1.35,0.55,0.66),0.60,3)
# Distinct broad chest slabs and central sternum.
plate("chest_left",( -0.69,5.94),0.88,0.88,-0.79,0.16,0.18,-0.08)
plate("chest_right",( 0.69,5.94),0.88,0.88,-0.79,0.16,0.18,0.08)
plate("sternum",(0,5.75),0.42,0.92,-0.89,0.12,0.10)
# Lower ribbed abdomen.
superellipsoid("abdomen",(0,0.02,4.88),(0.78,0.52,0.52),0.62,2)
for s in (-1,1):
    for k in range(3):
        plate("abdominal_rib",(s*(0.39+0.12*k),4.90),0.13,0.42,-0.53,0.07,0.04)

# Shoulder girdle: massive rounded shoulder bells sit higher and wider than head.
for s in (-1,1):
    superellipsoid("shoulder_bell",(s*1.73,-0.02,6.56),(0.91,0.78,0.78),0.58,3)
    superellipsoid("shoulder_front_shell",(s*1.76,-0.48,6.54),(0.78,0.39,0.63),0.58,2)
    plate("pauldron_outer_plate",(s*1.78,6.58),1.25,0.82,-0.78,0.12,0.24,s*0.06)
    cylinder("shoulder_emblem_disc",(s*1.79,-0.91,6.53),0.23,0.12,(0,1,0),24)
    # Hanging arm silhouette: upper arm leans outward, forearm angles inward.
    superellipsoid("upper_arm_joint",(s*1.90,0.00,5.62),(0.45,0.48,0.48),0.70,2)
    superellipsoid("upper_arm",(s*2.02,-0.02,5.05),(0.52,0.58,0.78),0.60,3,(0,0,s*0.10))
    superellipsoid("elbow",(s*2.08,-0.04,4.48),(0.48,0.50,0.42),0.66,2)
    cylinder("elbow_axle",(s*2.08,-0.48,4.48),0.22,0.13,(0,1,0),20)
    superellipsoid("forearm_gauntlet",(s*2.04,-0.14,3.91),(0.60,0.66,0.72),0.56,3,(0,0,-s*0.06))
    plate("forearm_front_guard",(s*2.04,3.93),0.82,0.88,-0.73,0.12,0.18)
    # Hand/fist with separate knuckle plates, not simple cuboid.
    superellipsoid("battlefist_palm",(s*2.02,-0.20,3.22),(0.48,0.48,0.40),0.62,2)
    for k in range(4):
        xx=s*2.02+(k-1.5)*0.20
        superellipsoid("fist_knuckle",(xx,-0.59,3.27),(0.105,0.16,0.15),0.58,1)

# Iconic Death's Head: tall skull-like cowl with tapered jaw, inset eyes and nose.
# It is deliberately a shaped polygon rather than an ellipsoid.
head_outline=[(-0.49,6.70),(-0.44,7.20),(-0.28,7.43),(0.28,7.43),(0.44,7.20),
              (0.49,6.70),(0.34,6.36),(0.18,6.22),(-0.18,6.22),(-0.34,6.36)]
poly_prism("death_head_shell",head_outline,-0.88,-0.24)
plate("skull_forehead",(0,7.13),0.60,0.28,-0.95,0.12,0.10)
for s in (-1,1):
    # Deep triangular eye sockets, slanted inward.
    eye=[(s*0.07,6.98),(s*0.37,7.02),(s*0.29,6.77),(s*0.10,6.73)]
    poly_prism("eye_socket",eye,-1.02,-0.98)
    superellipsoid("red_sensor",(s*0.22,-1.055,6.86),(0.075,0.035,0.065),0.55,2)
# Nose bridge and cheek/jaw silhouette.
poly_prism("nasal_ridge",[(-0.07,6.94),(0.07,6.94),(0.13,6.60),(0,6.49),(-0.13,6.60)],-1.04,-0.96)
poly_prism("jaw_bone",[(-0.30,6.48),(0.30,6.48),(0.20,6.28),(-0.20,6.28)],-1.00,-0.88)
plate("mouth_grille",(0,6.39),0.30,0.08,-1.03,0.05,0.02)
# Head side sensor and aerials.
for s in (-1,1):
    cylinder("temple_sensor",(s*0.48,-0.30,7.16),0.14,0.20,(1,0,0),16)
cylinder("top_antenna",(0,0.02,7.60),0.035,0.42,(0,0,1),10)

# Signature paired shoulder missile arrays (LRM-20 presentation), each with 10 ports.
for s in (-1,1):
    superellipsoid("missile_pod_body",(s*1.24,-0.65,6.27),(0.43,0.25,0.65),0.60,2)
    for row in range(5):
        for col in range(2):
            x=s*1.24+(col-0.5)*0.23
            z=6.68-row*0.20
            cylinder("missile_port",(x,-0.93,z),0.073,0.10,(0,1,0),16)
            cylinder("missile_bore",(x,-0.99,z),0.042,0.025,(0,1,0),12)

# Offset right-torso autocannon (viewer-left/right depends on view); prominent barrel.
superellipsoid("ac20_mount",(0.93,-0.58,5.28),(0.43,0.40,0.42),0.62,2)
cylinder("ac20_receiver",(0.93,-0.89,5.27),0.30,0.42,(0,1,0),20)
cylinder("ac20_barrel",(0.93,-1.28,5.27),0.19,0.72,(0,1,0),20)
cylinder("ac20_muzzle",(0.93,-1.66,5.27),0.26,0.18,(0,1,0),20)
# Visible arm laser barrels and wrist fittings.
for s in (-1,1):
    cylinder("arm_laser",(s*2.04,-0.82,3.90),0.10,0.34,(0,1,0),16)
# Chest-mounted small laser apertures.
for s in (-1,1):
    cylinder("medium_laser",(s*0.42,-0.94,5.62),0.10,0.10,(0,1,0),16)

# Back-mounted engine/heat-sink housings give the torso real depth.
superellipsoid("rear_power_hump",(0,0.63,5.66),(0.90,0.40,0.80),0.66,2)
for s in (-1,1):
    superellipsoid("rear_heat_sink",(s*0.73,0.86,5.66),(0.32,0.20,0.56),0.60,2)

# Combine as STL. Keep intersecting shells; this is a visual prototype, not yet
# a boolean-unified watertight print mesh.
combined=trimesh.util.concatenate(parts)
combined.remove_unreferenced_vertices()
OUT.parent.mkdir(parents=True,exist_ok=True)
combined.export(OUT)
print(f"Atlas V3: {len(combined.vertices)} vertices, {len(combined.faces)} triangles, {len(parts)} parts")
print(f"Bounds: {combined.bounds.tolist()}")
print(f"Watertight: {combined.is_watertight}")
