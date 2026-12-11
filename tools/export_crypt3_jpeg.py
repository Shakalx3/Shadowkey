#!/usr/bin/env python3
"""Render a top-down Crypt3 diagnostic JPEG from the original zone resources.

Grid cell values are shown as categorical diagnostics, not assigned collision
semantics. Entity coordinates are plotted in their source x/y plane (8.8 / 256).
"""
from pathlib import Path
import struct, zlib
from PIL import Image, ImageDraw, ImageFont

def decode(path):
    b=path.read_bytes()
    if b[4:6] != b"\x78\x9c": raise ValueError(f"bad zlib header: {path}")
    raw=zlib.decompress(b[4:])
    if len(raw)!=struct.unpack_from("<I",b)[0]: raise ValueError("length mismatch")
    return raw

def cstr(b):
    return b.split(b"\0",1)[0].decode("ascii","replace").strip()

def category(s):
    s=s.lower()
    if "barrel" in s: return "Barrel"
    if "chest" in s: return "Chest"
    if "ironmaiden" in s: return "Iron maiden"
    if "crate" in s: return "Crate"
    if "urn" in s: return "Urn"
    if "aletap" in s: return "Ale tap"
    if "brazier" in s: return "Brazier"
    if "torch" in s: return "Torch"
    if "door" in s: return "Door"
    if any(k in s for k in ("monster","umbra","ghost","wolf","rat","shade","floater","ghast")): return "Creature"
    return "Other"

def main():
    zone=Path("source_bundle/shadowkey_step35_work/game_assets/The_Elder_Scrolls_Travels_Shadowkey/system/apps/6R51")
    zmp=decode(zone/"Crypt3.zmp")
    w,h=struct.unpack_from("<HH",zmp,128)
    if (w,h)!=(128,128): raise ValueError(f"unexpected grid {w}x{h}")
    cells=[struct.unpack_from("<HHH",zmp,132+i*6) for i in range(w*h)]
    ent=(zone/"Crypt3.ent").read_bytes()
    n=struct.unpack_from("<I",ent)[0]
    if len(ent)!=4+n*72: raise ValueError("bad entity table")
    pth=(zone/"Crypt3.pth").read_bytes()
    pc=struct.unpack_from("<H",pth,0x42)[0]
    if len(pth)!=0x46+pc*8: raise ValueError("bad path table")
    scale=6; margin=90; top=92
    im=Image.new("RGB",(w*scale+margin*2,h*scale+top+margin),(22,26,32))
    d=ImageDraw.Draw(im)
    font=ImageFont.load_default()
    # Raw field0 categories; colors deliberately have no semantic labels.
    colors={0:(220,220,220),1:(194,147,75),2:(48,53,60)}
    for y in range(h):
      for x in range(w):
        v=cells[y*w+x][0]
        col=colors.get(v,((v*53)&255,(v*97)&255,(v*193)&255))
        x0=margin+x*scale; y0=top+y*scale
        d.rectangle((x0,y0,x0+scale-1,y0+scale-1),fill=col)
    def xy(x,y):
      return (margin+x*scale,top+(h-y)*scale)
    path=[]
    for i in range(pc):
      xr,yr=struct.unpack_from("<II",pth,0x46+i*8)
      path.append(xy(xr/256,yr/256))
    if len(path)>1: d.line(path,fill=(255,214,72),width=2)
    palette={"Barrel":(255,55,55),"Chest":(40,110,255),"Iron maiden":(255,0,220),
      "Crate":(255,145,35),"Urn":(120,50,190),"Ale tap":(0,180,180),
      "Brazier":(255,90,0),"Torch":(255,235,0),"Door":(30,160,100),
      "Creature":(30,30,30),"Other":(80,80,80)}
    rows=[]
    for i in range(n):
      rec=ent[4+i*72:4+(i+1)*72]
      xr,yr,zr=struct.unpack_from("<iii",rec,0)
      x,y,z=xr/256,yr/256,zr/256
      script=cstr(rec[40:72])
      cat=category(script)
      px,py=xy(x,y)
      col=palette[cat]
      r=4 if cat in ("Barrel","Chest","Iron maiden","Crate","Urn","Ale tap") else 2
      d.ellipse((px-r,py-r,px+r,py+r),fill=col,outline=(0,0,0))
      if cat in ("Barrel","Chest","Iron maiden","Crate","Urn","Ale tap"):
        d.text((px+4,py-7),str(i),fill=(0,0,0),stroke_width=1,stroke_fill=(255,255,255),font=font)
        rows.append((i,cat,script,x,y,z))
    d.text((margin,18),"SHADOWKEY — CRYPT3 / TOP-DOWN DIAGNOSTIC",fill=(245,245,245),font=ImageFont.load_default())
    d.text((margin,38),f"128x128 grid | {n} entities | yellow line: UmbraKeth path | labels: entity index",fill=(205,210,218),font=font)
    legend_y=top+h*scale+12
    d.text((margin,legend_y),"PROP MARKERS:",fill=(245,245,245),font=font)
    xcur=margin+90
    for cat,col in palette.items():
      if cat in ("Barrel","Chest","Iron maiden","Crate","Urn","Ale tap"):
        d.ellipse((xcur,legend_y,xcur+8,legend_y+8),fill=col)
        d.text((xcur+12,legend_y),cat,fill=(235,235,235),font=font)
        xcur+=100
    out=zone/"Crypt3_topdown_props.jpg"
    im.save(out,"JPEG",quality=94,optimize=True)
    (zone/"Crypt3_topdown_props.txt").write_text(
      "Diagnostic only: field0 colors are raw categories, not confirmed walkability/walls.\n"+
      "Entity coordinates plotted as x/y from Crypt3.ent, signed 8.8 divided by 256.\n"+
      "Prop index, category, script, x, y, z\n"+
      "\n".join(f"{i}\t{cat}\t{sc}\t{x:.3f}\t{y:.3f}\t{z:.3f}" for i,cat,sc,x,y,z in rows)+"\n",
      encoding="utf-8")
    print(f"Wrote {out}; {len(rows)} labelled prop placements; {pc} path points.")
if __name__=="__main__": main()
