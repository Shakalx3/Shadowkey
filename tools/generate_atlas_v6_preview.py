#!/usr/bin/env python3
"""Atlas AS7-D V6: rebuilt proportions and 3D massing; preview only."""
from pathlib import Path
import numpy as np
import trimesh
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from mpl_toolkits.mplot3d.art3d import Poly3DCollection

OUT = Path("dist/atlas_as7d_v6_preview.png")
parts = []

def loft(name, sections, bevel=.18):
    # Each section: (z, half_width, half_depth, center_y).
    # Eight-point chamfered cross-sections create real depth, not flat extrusions.
    verts, faces = [], []
    for z, w, d, cy in sections:
        b = min(bevel, w*.42, d*.42)
        ring = [(-w+b,cy-d), (w-b,cy-d), (w,cy-d+b), (w,cy+d-b),
                (w-b,cy+d), (-w+b,cy+d), (-w,cy+d-b), (-w,cy-d+b)]
        verts.extend([[x,y,z] for x,y in ring])
    n = 8
    for k in range(len(sections)-1):
        for j in range(n):
            a=k*n+j; b=k*n+(j+1)%n; c=(k+1)*n+(j+1)%n; d=(k+1)*n+j
            faces.append([a,b,c]); faces.append([a,c,d])
    for j in range(1,n-1):
        faces.append([0,j+1,j])
        top=(len(sections)-1)*n
        faces.append([top,top+j,top+j+1])
    mesh=trimesh.Trimesh(vertices=verts,faces=faces,process=True)
    mesh.metadata["name"]=name
    parts.append(mesh)

def block(name, center, size, bevel=.08):
    # Chamfered rectangular armor module built as a loft.
    x,y,z=center; w,dep,h=size
    loft(name, [(z-h/2,w/2,dep/2,y),(z-h/2+bevel,w/2,dep/2,y),
                (z+h/2-bevel,w/2*.96,dep/2*.96,y),(z+h/2,w/2*.88,dep/2*.88,y)], bevel)

def panel(name, x, z, w, h, y, depth=.10, tilt=0):
    # Narrow raised armor rib on the front plane.
    block(name,(x,y,z),(w,depth,h),.035)

# Legs: wide stance, heavy lower legs, distinct knees and thighs.
for s in (-1,1):
    x=s*1.12
    block("foot",(x,-.12,.43),(1.32,1.72,.82),.12)
    block("toe_armor",(x,-.99,.53),(1.22,.28,.48),.07)
    loft("lower_leg",[(.78,.52,.62,-.02),(1.12,.56,.67,.02),
                      (2.35,.49,.59,.08),(2.72,.42,.52,.10)],.13)
    block("shin_front",(x,-.59,1.88),(.78,.20,1.30),.08)
    block("knee",(x,-.02,2.88),(.92,1.02,.52),.12)
    loft("thigh",[(3.10,.48,.54,.04),(3.38,.60,.66,.02),
                  (4.38,.62,.68,.03),(4.68,.48,.57,.05)],.14)
    block("thigh_front",(x,-.62,3.92),(.88,.18,.92),.08)
    panel("thigh_groove",x,3.92,.08,.76,-.735,.05)

# Pelvis and torso: deep, tapered, forward-leaning armor mass.
loft("pelvis",[(4.30,1.28,.78,.02),(4.55,1.55,.88,.00),
               (4.98,1.48,.84,.02),(5.18,1.16,.72,.05)],.20)
block("pelvis_front",(0,-.83,4.62),(1.75,.22,.54),.10)
loft("torso_hull",[(4.88,1.45,.78,.05),(5.22,1.72,.91,.02),
                   (5.82,1.88,1.00,.00),(6.72,2.02,1.04,.02),
                   (7.30,1.82,.94,.06),(7.62,1.42,.78,.08)],.22)
# Deep chest armor, shoulder line and lower rib cage.
loft("chest_breastplate",[(5.68,1.66,.26,-.91),(5.88,1.88,.34,-.91),
                          (6.70,1.86,.34,-.91),(7.10,1.48,.30,-.91)],.15)
block("sternum",(0,-1.30,6.42),(.54,.18,.92),.08)
for s in (-1,1):
    # Sloped pectoral planes and rib armor.
    block("pectoral",(s*.91,-1.25,6.58),(1.12,.20,.88),.12)
    for k in range(2):
        panel("rib_detail",s*(.65+k*.24),5.72,.11,.34,-1.18,.06)

# Integrated head/cockpit: recessed into torso, no neck or skull-on-a-stick.
loft("head_recess",[(7.08,.48,.42,-.22),(7.30,.58,.48,-.25),
                    (7.72,.52,.43,-.20),(7.96,.36,.34,-.16)],.10)
block("brow",(0,-.70,7.70),(.96,.20,.22),.06)
block("visor",(0,-.83,7.48),(.58,.10,.12),.035)
block("jaw",(0,-.67,7.22),(.72,.18,.24),.06)

# Broad, sloping shoulder assemblies; arm mass hangs below shoulder line.
for s in (-1,1):
    loft("shoulder",[(6.02,.42,.55,.00),(6.28,.68,.70,.00),
                     (6.92,.82,.72,.03),(7.32,.68,.60,.05)],.18)
    block("shoulder_face",(s*2.35,-.67,6.78),(1.02,.22,.92),.13)
    loft("upper_arm",[(4.78,.40,.48,.02),(5.08,.50,.54,.02),
                      (5.94,.48,.55,.02),(6.18,.38,.48,.02)],.12)
    block("elbow",(s*2.40,-.03,4.86),(.82,.92,.44),.10)
    loft("forearm",[(3.38,.48,.55,.02),(3.68,.58,.62,.02),
                    (4.56,.53,.60,.02),(4.84,.43,.50,.02)],.13)
    block("forearm_plate",(s*2.42,-.66,4.12),(.78,.20,.90),.10)
    block("fist",(s*2.40,-.03,3.18),(.86,.92,.68),.12)
    block("knuckles",(s*2.40,-.55,3.32),(.72,.16,.28),.05)

# Correct AS7-D torso hardpoints: AC/20 right torso; LRM/SRM left torso.
# Distinct recessed apertures, not shoulder-mounted missile pods.
block("ac20_housing",(1.12,-1.24,5.88),(.92,.24,.82),.10)
for x,z,r in ((.92,5.90,.20),(1.30,5.90,.20)):
    # Cylinders face forward (-Y).
    cyl=trimesh.creation.cylinder(radius=r,height=.18,sections=24)
    cyl.apply_transform(trimesh.transformations.rotation_matrix(np.pi/2,[1,0,0]))
    cyl.apply_translation([x,-1.43,z]); parts.append(cyl)
block("missile_housing",(-1.12,-1.20,6.02),(.92,.22,.82),.10)
for row in range(3):
    for col in range(3):
        x=-1.38+col*.25; z=6.26-row*.23
        cyl=trimesh.creation.cylinder(radius=.075,height=.10,sections=16)
        cyl.apply_transform(trimesh.transformations.rotation_matrix(np.pi/2,[1,0,0]))
        cyl.apply_translation([x,-1.36,z]); parts.append(cyl)

# Rear engine block and side torso depth.
loft("rear_engine",[(5.30,1.22,.42,1.00),(5.58,1.48,.48,1.02),
                    (6.94,1.38,.48,1.02),(7.22,1.10,.40,1.00)],.15)
for s in (-1,1):
    for k in range(3):
        block("rear_vent",(s*.72,1.50,5.88+k*.30),(.48,.08,.10),.025)

# Render orthographic views with equal world scale.
fig=plt.figure(figsize=(15,6),dpi=170)
views=[(0,0,"FRONT"),(0,90,"SIDE"),(10,-58,"THREE-QUARTER")]
for i,(el,az,title) in enumerate(views,1):
    ax=fig.add_subplot(1,3,i,projection="3d")
    for m in parts:
        fc=m.vertices[m.faces]
        coll=Poly3DCollection(fc,linewidths=.10,edgecolors=(.07,.08,.09,.65))
        coll.set_facecolor((.43,.48,.52,1))
        ax.add_collection3d(coll)
    ax.set_xlim(-3.45,3.45); ax.set_ylim(-1.9,1.9); ax.set_zlim(0,8.15)
    ax.set_box_aspect((6.9,3.8,8.15)); ax.view_init(elev=el,azim=az)
    ax.set_axis_off(); ax.set_title(title,fontsize=11)
fig.subplots_adjust(left=0,right=1,bottom=0,top=.93,wspace=.02)
OUT.parent.mkdir(parents=True,exist_ok=True)
fig.savefig(OUT,bbox_inches="tight",pad_inches=.05)
print(f"V6 preview generated: {OUT}; components={len(parts)}")
