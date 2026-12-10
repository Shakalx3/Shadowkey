#!/usr/bin/env python3
"""Export a compact walkability grid and 64x64 atlas crop for any compatible zone."""
from __future__ import annotations
import pathlib
import struct
import zlib

WIDTH = 64
HEIGHT = 64
GRID_W = 128
GRID_H = 128

def decode(path: pathlib.Path) -> bytes:
    blob = path.read_bytes()
    declared = struct.unpack_from("<I", blob)[0]
    raw = zlib.decompress(blob[4:])
    if len(raw) != declared:
        raise ValueError(f"{path.name}: decoded size mismatch")
    return raw

def rgb565(r: int, g: int, b: int) -> int:
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)

def write_array(out, ctype: str, name: str, values: list[int], per_line: int = 16) -> None:
    out.write(f"static const {ctype} {name}[{len(values)}] = {{\n")
    for i in range(0, len(values), per_line):
        out.write("    " + ", ".join(str(v) for v in values[i:i+per_line]) + ",\n")
    out.write("};\n\n")

def main() -> None:
    import argparse
    ap = argparse.ArgumentParser()
    ap.add_argument("zone", type=pathlib.Path)
    ap.add_argument("output", type=pathlib.Path)
    ap.add_argument("--map", default="Crypt3", help="zone resource basename (default: Crypt3)")
    ap.add_argument("--no-texture", action="store_true", help="export only walkability data; omit all texture pixels")
    args = ap.parse_args()
    root = args.zone
    zone_name = args.map
    zone_bytes = zone_name.encode("ascii")

    zmp = decode(root / f"{zone_name}.zmp")
    if len(zmp) < 132 or zmp[:len(zone_bytes)] != zone_bytes:
        raise ValueError(f"invalid {zone_name}.zmp header")
    width, height = struct.unpack_from("<HH", zmp, 128)
    if (width, height) != (GRID_W, GRID_H):
        raise ValueError(f"unexpected grid size {width}x{height}")
    if len(zmp) != 132 + width * height * 6:
        raise ValueError("unexpected Crypt3 grid payload size")
    walkable = []
    for i in range(width * height):
        field0 = struct.unpack_from("<H", zmp, 132 + i * 6)[0]
        walkable.append(1 if field0 == 0 else 0)

    texture = []
    if not args.no_texture:
        ztx = decode(root / f"{zone_name}.ztx")
        palette = (root / f"{zone_name}.pal").read_bytes()
        if len(ztx) != 1 + 768 * 384 or len(palette) != 768:
            raise ValueError(f"unexpected {zone_name} texture or palette size")
        source = ztx[1:]
        # Provisional 64x64 wall atlas crop; omitted for lightweight flat-color mode.
        for y in range(HEIGHT):
            for x in range(WIDTH):
                index = source[y * 768 + x]
                r, g, b = palette[index * 3:index * 3 + 3]
                texture.append(rgb565(r, g, b))

    args.output.parent.mkdir(parents=True, exist_ok=True)
    with args.output.open("w", encoding="ascii", newline="\n") as out:
        out.write("// Generated from zone grid and texture resources; do not edit by hand.\n")
        out.write("#ifndef SHADOWKEY_LEVEL_DATA_H\n#define SHADOWKEY_LEVEL_DATA_H\n\n")
        out.write("static const TInt KLevelWidth = 128;\n")
        out.write("static const TInt KLevelHeight = 128;\n")
        out.write("static const TInt KWallTextureWidth = 64;\n")
        out.write("static const TInt KWallTextureHeight = 64;\n\n")
        write_array(out, "TUint8", "KLevelWalkable", walkable, 32)
        if texture:
            write_array(out, "TUint16", "KWallTexture", texture, 16)
        out.write("#endif\n")
    print(f"Exported {sum(walkable)} walkable cells from 128x128 {zone_name} grid")
    print(f"Exported {len(texture)} RGB565 texels from {zone_name} texture atlas" if texture else "Texture export skipped (--no-texture)")
    print("Starting position is fixed in the native viewer; movement collision uses field0 == 0.")

if __name__ == "__main__":
    main()
