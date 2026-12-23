#!/usr/bin/env python3
"""Atlas AS7-D V4: proportion-led reconstruction from front/side reference art.
Creates STL plus front/side/three-quarter inspection renders.
"""
from pathlib import Path
import math
import numpy as np
import trimesh
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from mpl_toolkits.mplot3d.art3d import Poly3DCollection

OUT=Path("dist/atlas_as7d_v4.stl")
PREVIEW=Path("dist/atlas_as7d_v4_views.png")
parts=[]

def add(name,m):
    m.metadata["name"]=name
    parts.append(m)

def ell(name,c,sc,exp=.72,sub=3,rot=None):
    m=trimesh.creation.icosphere(subdivisions=sub,radius=1)
    v=np.sign(m.vertices)*np.power(np.abs(m.vertices),exp)
    m.vertices=v*np.asarray(sc)
    if rot is not None:
        m.apply_transform(trimesh.transformations.euler_matrix(*rot,axes="sxyz"))
    m.apply_translation(c)
    add(name,m)

def prism(name,outline,yf,yb):
    n=len(outline)
    v=[[x,yf,z] for x,z in outline]+[[x,yb,z] for x,z in outline]
    f=[]
    for i in range(1,n-1):
        f.extend([[0,i+1,i],[n,n+i,n+i+1]])
    for i in range(n):
        j=(i+1)%n
        f.extend([[i,j,n+j],[i,n+j,n+i]])
    add(name,trimesh.Trimesh(vertices=v,faces=f,process=True))

def plate(name,x,z,w,h,y,depth=.12,ch=.12,tilt=0):
    p=[(-w/2+ch,-h/2),(w/2-ch,-h/2),(w/2,-h/2+ch),(w/2,h/2-ch),
       (w/2-ch,h/2),(-w/2+ch,h/2),(-w/2,h/2-ch),(-w/2,-h/2+ch)]
    ca,sa=math.cos(tilt),math.sin(tilt)
    p=[(x+a*ca-b*sa,z+a*sa+b*ca) for a,b in p]
    prism(name,p,y-depth/2,y+depth/2)

def cyl(name,c,r,l,axis=(0,1,0),n=20):
    m=trimesh.creation.cylinder(radius=r,height=l,sections=n)
    m.apply_transform(trimesh.geometry.align_vectors([0,0,1],axis))
    m.apply_translation(c); add(name,m)

# Reference proportions: broad, nearly square upper body; relatively short,
# heavy legs; shoulders span almost the full height of the torso.
# Feet / legs (ground z=0; total height about 9.0)
for s in (-1,1):
    x=s*1.12
    ell("wide_boot",(x,-.30,.38),(.77,.94,.38),.62,2)
    ell("boot_ankle",(x,.12,.68),(.52,.56,.34),.66,2)
    plate("toe_cap",x,.40,1.08,.40,-1.02,.16,.18)
    ell("ankle_joint",(x,.03,1.05),(.39,.46,.40),.7,2)
    # Thick rectangular shins with wide front armor and visible side pistons.
    ell("lower_leg",(x,.04,1.92),(.66,.68,.94),.62,3)
    plate("shin_main",x,1.96,1.06,1.26,-.62,.20,.16)
    plate("shin_upper_lip",x,2.52,.98,.25,-.72,.12,.10)
    ell("shin_side_guard",(x+s*.49,-.02,1.95),(.22,.58,.72),.62,2)
    cyl("ankle_hinge",(x,-.60,1.10),.27,.14,(0,1,0),20)
    # Circular knee discs are a key visible feature.
    ell("knee_block",(x,-.02,3.02),(.69,.66,.54),.62,2)
    cyl("knee_disc",(x,-.72,3.03),.36,.16,(0,1,0),24)
    cyl("knee_inner",(x,-.82,3.03),.17,.08,(0,1,0),20)
    ell("thigh",(x,.08,3.78),(.70,.68,.72),.65,3)
    plate("thigh_front",x,3.78,1.02,.96,-.57,.16,.16)
    # Raised X-shaped armor detail on upper thigh.
    plate("thigh_crossbar_a",x,3.78,.76,.10,-.69,.06,.03,math.pi/4)
    plate("thigh_crossbar_b",x,3.78,.76,.10,-.70,.06,.03,-math.pi/4)

# Central pelvis and narrow waist.
ell("pelvis_core",(0,.08,4.22),(1.05,.68,.58),.62,3)
plate("pelvis_front",0,4.22,1.90,.78,-.60,.18,.18)
ell("waist_joint",(0,.08,4.78),(.64,.55,.42),.68,2)
for s in (-1,1):
    ell("hip_flare",(s*.94,-.02,4.28),(.48,.62,.48),.62,2)
    cyl("hip_hydraulic",(s*.56,-.52,4.48),.11,.48,(0,0,1),12)

# Main chest hull: broad rectangular shield with clipped lower corners and
# sloping upper shoulders, instead of a narrow stacked torso.
torso_outline=[(-1.72,4.96),(-1.92,5.25),(-1.92,6.70),(-1.60,7.18),
               (-.62,7.38),(.62,7.38),(1.60,7.18),(1.92,6.70),
               (1.92,5.25),(1.72,4.96)]
prism("torso_armored_hull",torso_outline,-.66,.72)
ell("rear_engine_housing",(0,.72,6.22),(1.30,.48,1.12),.68,3)
# Front chest armor panels, deliberately broad and planar.
plate("left_pectoral",-.94,6.63,1.62,1.05,-.78,.20,.16,-.04)
plate("right_pectoral",.94,6.63,1.62,1.05,-.78,.20,.16,.04)
plate("center_chest",0,6.15,.88,1.15,-.88,.18,.12)
# lower chest grille and four rib vents
for s in (-1,1):
    plate("lower_rib_panel",s*.86,5.48,.72,.48,-.80,.14,.08)
    for k in range(4):
        plate("rib_vent",s*(.64+k*.14),5.48,.055,.32,-.90,.05,.02)
# Main chest panel seams and bolts.
for x in (-1.35,-.92,-.46,.46,.92,1.35):
    cyl("chest_bolt",(x,-.91,6.72),.055,.07,(0,1,0),12)

# Shoulders: big domed shoulder bells, nearly level with skull crown.
for s in (-1,1):
    ell("shoulder_ball",(s*2.18,.00,7.05),(.91,.82,.83),.62,3)
    ell("shoulder_front_cap",(s*2.20,-.42,7.03),(.82,.52,.70),.62,3)
    plate("shoulder_top_armor",s*2.20,7.37,1.48,.52,-.65,.16,.20,s*.05)
    # Outer shoulder band and circular side pivot.
    plate("shoulder_outer_band",s*2.66,6.98,.25,.90,-.54,.18,.07)
    cyl("shoulder_side_hub",(s*2.87,.02,6.98),.30,.20,(1,0,0),24)

# Arms hang beside the torso, with huge forearms and blocky fists.
for s in (-1,1):
    ell("upper_arm_socket",(s*2.12,.02,6.16),(.54,.56,.58),.68,2)
    ell("upper_arm",(s*2.27,.04,5.55),(.57,.60,.83),.62,3,(0,0,-s*.08))
    plate("upper_arm_front",s*2.28,5.60,.94,1.10,-.54,.16,.16)
    ell("elbow_joint",(s*2.28,-.02,4.88),(.53,.54,.48),.68,2)
    cyl("elbow_cap",(s*2.28,-.58,4.88),.25,.13,(0,1,0),20)
    ell("forearm_gauntlet",(s*2.25,-.08,4.28),(.68,.72,.75),.58,3,(0,0,s*.06))
    plate("forearm_face",s*2.25,4.28,1.12,1.18,-.69,.18,.17)
    # Weapon housings / circular ports on outer forearms.
    for k in range(3):
        cyl("forearm_weapon_port",(s*(2.25+(k-1)*.25),-.83,4.28),.095,.10,(0,1,0),16)
    ell("fist",(s*2.23,-.12,3.48),(.60,.60,.48),.60,2)
    plate("fist_knuckle_plate",s*2.23,3.55,.92,.46,-.62,.14,.10)
    for k in range(4):
        ell("knuckle",(s*2.23+(k-1.5)*.22,-.72,3.52),(.105,.13,.16),.6,1)

# Head is a compact skull-shaped armored cockpit, seated in upper chest.
ell("neck",(0,.02,7.32),(.46,.48,.42),.7,2)
head=[(-.57,7.34),(-.54,7.90),(-.36,8.20),(-.18,8.28),(.18,8.28),
      (.36,8.20),(.54,7.90),(.57,7.34),(.39,7.10),(.18,7.02),
      (-.18,7.02),(-.39,7.10)]
prism("skull_cockpit",head,-.98,-.28)
plate("skull_forehead",0,8.04,.78,.28,-1.04,.12,.10)
# Deep eye sockets and narrow glowing sensors.
for s in (-1,1):
    prism("eye_socket",[(s*.10,7.88),(s*.40,7.91),(s*.31,7.66),(s*.12,7.65)],-1.075,-1.02)
    ell("eye_lens",(s*.24,-1.10,7.77),(.09,.04,.075),.55,2)
# nose bridge, cheek bones and grille teeth
prism("nose_bridge",[(-.10,7.82),(.10,7.82),(.16,7.49),(0,7.39),(-.16,7.49)],-1.10,-1.00)
plate("jaw_plate",0,7.25,.66,.25,-1.04,.10,.08)
for k in range(5):
    plate("mouth_tooth",(k-2)*.105,7.24,.055,.16,-1.12,.04,.015)
for s in (-1,1):
    cyl("temple_sensor",(s*.54,-.48,8.02),.12,.18,(1,0,0),16)
cyl("head_antenna",(0,.00,8.45),.035,.42,(0,0,1),10)

# AS7-D weapon placement: left torso LRM-20 pod; right torso AC/20; lasers.
# Missile pod is a rectangular, tilted shoulder-side bank with 5x4 ports.
ell("lrm_pod_housing",(-1.35,-.78,6.32),(.48,.30,.68),.62,2)
for row in range(5):
    for col in range(4):
        x=-1.62+col*.18
        z=6.72-row*.20
        cyl("lrm_tube",(x,-1.04,z),.066,.12,(0,1,0),16)
        cyl("lrm_bore",(x,-1.115,z),.038,.025,(0,1,0),12)
# AC/20 large protruding barrel on right torso.
ell("ac20_mount",(.98,-.80,5.92),(.44,.34,.40),.62,2)
cyl("ac20_receiver",(.98,-1.02,5.92),.30,.36,(0,1,0),24)
cyl("ac20_barrel",(.98,-1.36,5.92),.20,.72,(0,1,0),24)
cyl("ac20_muzzle",(.98,-1.76,5.92),.27,.18,(0,1,0),24)
# Two rear-facing center-torso lasers, plus arm-mounted medium lasers.
for s in (-1,1):
    cyl("arm_medium_laser",(s*2.25,-.88,4.28),.12,.12,(0,1,0),18)
for s in (-1,1):
    cyl("rear_laser",(s*.28,.91,5.62),.10,.10,(0,1,0),16)

# Side/rear mechanical detailing: heat sink blocks, panel ribs, pistons.
for s in (-1,1):
    for z in (5.62,5.90,6.18):
        ell("side_armor_bolt",(s*1.91,.02,z),(.07,.08,.07),.6,1)
    for k in range(4):
        plate("rear_vent",s*.82,6.15+k*.12,.34,.055,.99,.06,.02)
    cyl("rear_shoulder_pivot",(s*2.20,.80,7.02),.24,.18,(1,0,0),20)

combined=trimesh.util.concatenate(parts)
combined.remove_unreferenced_vertices()
OUT.parent.mkdir(parents=True,exist_ok=True)
combined.export(OUT)
print(f"Atlas AS7-D V4: {len(combined.vertices)} vertices, {len(combined.faces)} triangles, {len(parts)} components")
print(f"Bounds: {combined.bounds.tolist()} | watertight={combined.is_watertight}")

# Render orthographic front, side and three-quarter views from the actual mesh.
fig=plt.figure(figsize=(14,5),dpi=170)
views=[(0,-1,0,"FRONT"),(1,0,0,"SIDE"),(1,-1,.35,"3/4")]
for i,(azvec,title) in enumerate([]):
    pass
for i,(elev,azim,title) in enumerate([(0,0,"FRONT"),(0,90,"SIDE"),(16,-58,"THREE-QUARTER")],1):
    ax=fig.add_subplot(1,3,i,projection="3d")
    for m in parts:
        faces=m.vertices[m.faces]
        coll=Poly3DCollection(faces,linewidths=.035,edgecolors=(.18,.18,.18,.38))
        coll.set_facecolor((.66,.68,.70,1))
        ax.add_collection3d(coll)
    ax.set_xlim(-3.35,3.35); ax.set_ylim(-2.2,1.6); ax.set_zlim(0,8.8)
    ax.view_init(elev=elev,azim=azim)
    ax.set_box_aspect((6.7,3.8,8.8))
    ax.set_axis_off(); ax.set_title(title,fontsize=11,pad=2)
fig.subplots_adjust(left=0,right=1,bottom=0,top=.93,wspace=.02)
fig.savefig(PREVIEW,bbox_inches="tight",pad_inches=.05)
print(f"Preview: {PREVIEW}")
