#!/usr/bin/env python3
"""Atlas AS7-D V5 silhouette study. Preview only; no STL is released."""
from pathlib import Path
import numpy as np
import trimesh
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from mpl_toolkits.mplot3d.art3d import Poly3DCollection

OUT=Path("dist/atlas_as7d_v5_preview.png")
parts=[]

def poly(name, pts, y0, y1):
    n=len(pts)
    v=[[x,y0,z] for x,z in pts]+[[x,y1,z] for x,z in pts]
    f=[]
    for i in range(1,n-1):
        f += [[0,i,i+1],[n,n+i+1,n+i]]
    for i in range(n):
        j=(i+1)%n
        f += [[i,j,n+j],[i,n+j,n+i]]
    m=trimesh.Trimesh(vertices=v,faces=f,process=True)
    m.metadata["name"]=name
    parts.append(m)

def plate(name,x,z,w,h,y,cut=.12,depth=.12,angle=0):
    # clipped-corner hard-surface panel
    q=[(-w/2+cut,-h/2),(w/2-cut,-h/2),(w/2,-h/2+cut),
       (w/2,h/2-cut),(w/2-cut,h/2),(-w/2+cut,h/2),
       (-w/2,h/2-cut),(-w/2,-h/2+cut)]
    c,s=np.cos(angle),np.sin(angle)
    pts=[(x+a*c-b*s,z+a*s+b*c) for a,b in q]
    poly(name,pts,y-depth/2,y+depth/2)

def cylinder(name,x,z,r,y,depth,segments=16):
    t=np.linspace(0,2*np.pi,segments,endpoint=False)
    pts=[(x+r*np.cos(a),z+r*np.sin(a)) for a in t]
    poly(name,pts,y-depth/2,y+depth/2)

# Main silhouette is built from interlocking armor volumes, not primitive balls.
# Coordinates: 0 ground, 8.7 crown; front is negative Y.
# Feet: broad rectangular boots with unmistakable forward toe blocks.
for s in (-1,1):
    x=s*1.03
    poly("boot",[(x-.62,.22),(x+.62,.22),(x+.66,.52),(x+.53,.84),
                 (x-.52,.84),(x-.68,.54)],-.82,.48)
    plate("toe_cap",x,.48,1.18,.38,-.88,.12,.18)
    plate("boot_top",x,.82,.86,.28,-.48,.10,.12)
    # Shin armor: long tapering front plates with recessed side rails.
    poly("shin_core",[(x-.50,.92),(x+.50,.92),(x+.58,2.52),
                      (x+.38,2.92),(x-.38,2.92),(x-.58,2.52)],-.46,.48)
    poly("shin_face",[(x-.47,1.12),(x+.47,1.12),(x+.43,2.48),
                      (x+.25,2.70),(x-.25,2.70),(x-.43,2.48)],-.68,-.48)
    plate("shin_center_panel",x,1.95,.60,1.10,-.77,.12,.10)
    plate("shin_knee_lip",x,2.56,.84,.22,-.74,.07,.08)
    # Heavy knee joint and thigh with the signature X-braced armor.
    cylinder("knee_joint",x,3.05,.48,-.48,.20,20)
    poly("thigh",[(x-.58,3.20),(x+.58,3.20),(x+.64,4.30),
                  (x+.43,4.66),(x-.43,4.66),(x-.64,4.30)],-.54,.55)
    plate("thigh_face",x,3.91,.94,1.18,-.70,.14,.12)
    plate("thigh_x1",x,3.91,.82,.10,-.80,.025,.05,.80)
    plate("thigh_x2",x,3.91,.82,.10,-.81,.025,.05,-.80)

# Pelvis is wide and armored; waist barely visible, no hourglass silhouette.
poly("pelvis", [(-1.35,4.15),(-1.62,4.48),(-1.35,4.92),
                 (-.72,5.10),(.72,5.10),(1.35,4.92),
                 (1.62,4.48),(1.35,4.15)],-.66,.62)
plate("pelvis_apron",0,4.56,1.72,.60,-.79,.16,.16)
for s in (-1,1):
    plate("hip_guard",s*1.35,4.48,.48,.68,-.70,.12,.12,s*.10)

# Main torso: broad, tall armored slab with sloped shoulders and clipped corners.
poly("torso_shell",[(-1.82,4.88),(-2.02,5.25),(-2.02,6.82),
                    (-1.78,7.36),(-1.22,7.60),(-.58,7.68),
                    (.58,7.68),(1.22,7.60),(1.78,7.36),
                    (2.02,6.82),(2.02,5.25),(1.82,4.88)],-.82,.78)
# Broad chest plates, strongly angular and layered.
poly("left_pectoral",[(-1.78,6.55),(-1.54,7.24),(-.74,7.40),
                       (-.30,7.12),(-.42,6.38),(-1.42,6.18)],-.98,-.82)
poly("right_pectoral",[(1.78,6.55),(1.54,7.24),(.74,7.40),
                        (.30,7.12),(.42,6.38),(1.42,6.18)],-.98,-.82)
plate("central_chest_armor",0,6.52,.88,1.20,-1.03,.12,.12)
# Atlas' characteristic chest grid: six recessed square vents / cross braces.
for row,z in enumerate((5.72,6.12)):
    for col,x in enumerate((-.68,0,.68)):
        plate("chest_vent_frame",x,z,.56,.34,-1.08,.06,.08)
        plate("chest_cross_a",x,z,.44,.055,-1.14,.015,.045,.72)
        plate("chest_cross_b",x,z,.44,.055,-1.145,.015,.045,-.72)
# Lower abdominal armor and panel seams.
plate("abdomen_left",-0.53,5.25,.78,.42,-.95,.08,.12)
plate("abdomen_right",0.53,5.25,.78,.42,-.95,.08,.12)
for s in (-1,1):
    for k in range(3):
        plate("rib_slot",s*(.55+k*.16),5.24,.055,.22,-1.04,.01,.04)

# Head is integrated into the upper chest: squat armored skull/cockpit,
# no long neck, no antenna stalk. Recessed eye strip, angular cheek plates.
poly("head_housing",[(-.66,7.28),(-.58,7.90),(-.34,8.20),
                     (0,8.30),(.34,8.20),(.58,7.90),
                     (.66,7.28),(.42,7.05),(0,6.98),(-.42,7.05)],-1.08,-.42)
poly("brow",[(-.56,7.94),(-.30,8.17),(0,8.22),(.30,8.17),
             (.56,7.94),(.48,7.78),(0,7.84),(-.48,7.78)],-1.17,-1.08)
for s in (-1,1):
    poly("eye_recess",[(s*.08,7.76),(s*.43,7.80),(s*.32,7.56),
                       (s*.10,7.55)],-1.205,-1.17)
    cylinder("sensor_lens",s*.25,7.67,.065,-1.24,.05,12)
poly("nose_bridge",[(-.12,7.80),(.12,7.80),(.18,7.40),(0,7.30),(-.18,7.40)],-1.24,-1.16)
plate("lower_face_guard",0,7.20,.62,.22,-1.19,.07,.07)

# Massive shoulder assemblies are angular armor shoulders, not round balls.
for s in (-1,1):
    poly("shoulder_block",[(s*1.72,6.35),(s*1.82,7.25),(s*2.18,7.66),
                           (s*2.86,7.62),(s*3.12,7.30),(s*3.02,6.55),
                           (s*2.72,6.24),(s*2.02,6.18)],-.70,.62)
    plate("shoulder_face",s*2.45,7.00,1.18,.92,-.88,.16,.14,s*.06)
    plate("shoulder_top",s*2.42,7.56,1.24,.24,-.70,.07,.12)
    cylinder("shoulder_pivot",s*2.10,6.40,.27,-.82,.20,20)
    # Upper arms, elbow and huge armored forearms/fists.
    poly("upper_arm",[(s*1.98,5.18),(s*2.72,5.18),(s*2.88,6.20),
                      (s*2.56,6.52),(s*2.00,6.34)],-.66,.54)
    plate("upper_arm_front",s*2.43,5.82,.92,.82,-.82,.13,.14)
    cylinder("elbow",s*2.48,5.10,.36,-.70,.20,18)
    poly("forearm",[(s*1.90,3.72),(s*2.90,3.72),(s*3.00,4.78),
                    (s*2.76,5.18),(s*2.08,5.18),(s*1.86,4.82)],-.78,.50)
    plate("forearm_main",s*2.39,4.45,1.10,1.08,-.94,.16,.16)
    plate("forearm_outer",s*2.88,4.46,.22,.78,-.84,.06,.10)
    # Hand/fist block, with knuckle geometry integrated into silhouette.
    poly("fist",[(s*1.98,3.10),(s*2.80,3.10),(s*2.92,3.50),
                 (s*2.76,3.86),(s*2.02,3.86),(s*1.88,3.52)],-.80,.42)
    plate("fist_knuckle",s*2.40,3.62,.82,.34,-.94,.07,.10)

# Weapon hardpoints: MWO-style asymmetric torso loadout.
# Left torso (viewer right): missile cluster integrated into upper torso/shoulder.
poly("lrm_mount",[(-1.78,6.12),(-1.56,6.72),(-1.04,6.84),(-.78,6.54),
                  (-.88,5.98),(-1.50,5.86)],-1.12,-.98)
for r in range(4):
    for c in range(3):
        cylinder("lrm_cell",-1.48+c*.19,6.54-r*.16,.062,-1.19,.10,12)
# Right torso autocannon: prominent twin circular muzzle cluster at chest height.
poly("ac20_mount",[(.72,5.56),(.80,6.16),(1.30,6.28),(1.58,5.98),
                   (1.52,5.48),(1.02,5.34)],-1.18,-1.00)
for x,z,rad in ((1.10,5.82,.22),(1.48,5.82,.14)):
    cylinder("ac20_muzzle",x,z,rad,-1.29,.22,24)
    cylinder("ac20_bore",x,z,rad*.55,-1.42,.06,20)
# Medium laser ports in arm housings; central torso pair face rear on real AS7-D.
for s in (-1,1):
    cylinder("arm_laser",s*2.38,4.42,.10,-1.08,.12,16)

# Rear engine housing and side armor are visible in side/3-quarter inspection.
poly("rear_engine", [(-1.42,5.30),(-1.58,6.96),(-1.08,7.34),
                     (1.08,7.34),(1.58,6.96),(1.42,5.30)],.72,1.20)
for s in (-1,1):
    for k in range(4):
        plate("rear_heat_vent",s*.72,6.02+k*.18,.42,.08,1.24,.02,.05)

# Preview with clean orthographic panels and flat industrial shading.
fig=plt.figure(figsize=(14,6),dpi=170)
for i,(elev,azim,title) in enumerate([(0,0,"FRONT ORTHOGRAPHIC"),
                                      (0,90,"SIDE ORTHOGRAPHIC"),
                                      (12,-58,"THREE-QUARTER")],1):
    ax=fig.add_subplot(1,3,i,projection="3d")
    for m in parts:
        fc=m.vertices[m.faces]
        coll=Poly3DCollection(fc,linewidths=.12,edgecolors=(.08,.09,.10,.72))
        coll.set_facecolor((.48,.52,.55,1))
        ax.add_collection3d(coll)
    ax.set_xlim(-3.45,3.45); ax.set_ylim(-1.8,1.8); ax.set_zlim(0,8.65)
    ax.view_init(elev=elev,azim=azim)
    ax.set_box_aspect((6.9,3.6,8.65))
    ax.set_axis_off(); ax.set_title(title,fontsize=10,pad=1)
fig.subplots_adjust(left=0,right=1,bottom=0,top=.93,wspace=.02)
OUT.parent.mkdir(parents=True,exist_ok=True)
fig.savefig(OUT,bbox_inches="tight",pad_inches=.05)
print(f"V5 preview generated: {OUT}; components={len(parts)}")
