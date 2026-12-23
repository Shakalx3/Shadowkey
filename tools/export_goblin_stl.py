#!/usr/bin/env python3
"""Export the verified Shadowkey Goblin mesh (first geometry pose) as STL."""
import math
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from export_native_gles_goblin import read_model

zone = Path(sys.argv[1])
model = read_model((zone / "models.huge").read_bytes(), (zone / "models.idx").read_bytes())
vertices = model["frames"][0]
triangles = []
for face in model["faces"]:
    a, b, c = (vertices[corner[0]] for corner in face)
    ax, ay, az = a
    bx, by, bz = b
    cx, cy, cz = c
    ux, uy, uz = bx-ax, by-ay, bz-az
    vx, vy, vz = cx-ax, cy-ay, cz-az
    nx, ny, nz = uy*vz-uz*vy, uz*vx-ux*vz, ux*vy-uy*vx
    length = math.sqrt(nx*nx+ny*ny+nz*nz)
    if length == 0:
        continue
    n = (nx/length, ny/length, nz/length)
    triangles.append((n, (a,b,c)))

if not triangles:
    raise SystemExit("No non-degenerate triangles found")

out = Path("dist/goblin_shadowkey.stl")
out.parent.mkdir(parents=True, exist_ok=True)
header = b"Shadowkey Goblin - first geometry frame"
with out.open("wb") as f:
    f.write(header.ljust(80, b"\0"))
    f.write(struct.pack("<I", len(triangles)))
    for normal, points in triangles:
        f.write(struct.pack("<3f", *normal))
        for point in points:
            f.write(struct.pack("<3f", *(float(v) for v in point)))
        f.write(struct.pack("<H", 0))

print(f"Exported {out}: {len(vertices)} vertices, {len(triangles)} triangles, {out.stat().st_size} bytes")
print(f"Source texture: {model['width']}x{model['height']} RGB444 (not embedded in STL)")
