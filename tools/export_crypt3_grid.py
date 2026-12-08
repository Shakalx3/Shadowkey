#!/usr/bin/env python3
"""Decode and visualize the Crypt3 128x128 zone grid.

The three 16-bit cell fields are exported independently. Their exact engine
semantics are intentionally not assigned here; the path correlation check
only establishes that all UmbraKeth waypoints land on cells whose first field
is zero.
"""
from __future__ import annotations
import argparse
import collections
import json
import pathlib
import struct
import zlib

def decode(path: pathlib.Path) -> bytes:
    blob = path.read_bytes()
    if len(blob) < 6:
        raise ValueError(f"{path.name}: too short")
    declared = struct.unpack_from("<I", blob)[0]
    if blob[4:6] != b"\\x78\\x9c":
        raise ValueError(f"{path.name}: unexpected zlib signature {blob[4:6].hex()}")
    raw = zlib.decompress(blob[4:])
    if len(raw) != declared:
        raise ValueError(f"{path.name}: declared {declared}, decoded {len(raw)}")
    return raw

def write_bmp(path: pathlib.Path, width: int, height: int, rgb: list[tuple[int,int,int]]) -> None:
    if len(rgb) != width * height:
        raise ValueError("pixel count mismatch")
    rows = bytearray()
    for y in range(height - 1, -1, -1):
        for r, g, b in rgb[y * width:(y + 1) * width]:
            rows.extend((b & 255, g & 255, r & 255))
        rows.extend(b"\\0" * ((4 - (width * 3) % 4) % 4))
    offset = 14 + 40
    size = offset + len(rows)
    header = struct.pack("<2sIHHI", b"BM", size, 0, 0, offset)
    dib = struct.pack("<IiiHHIIiiII", 40, width, height, 1, 24, 0,
                      len(rows), 2835, 2835, 0, 0)
    path.write_bytes(header + dib + rows)

def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("zone", type=pathlib.Path)
    args = ap.parse_args()
    root = args.zone
    zmp = decode(root / "Crypt3.zmp")
    if len(zmp) < 132 or zmp[:6] != b"Crypt3":
        raise ValueError("unexpected Crypt3.zmp header")
    width, height = struct.unpack_from("<HH", zmp, 128)
    cells_data = zmp[132:]
    if width != 128 or height != 128 or len(cells_data) != width * height * 6:
        raise ValueError(f"unexpected grid dimensions/payload: {width}x{height}, {len(cells_data)} bytes")
    cells = [struct.unpack_from("<HHH", cells_data, i * 6) for i in range(width * height)]
    fields = [[c[k] for c in cells] for k in range(3)]

    zcp = decode(root / "Crypt3.zcp")
    tile_count = struct.unpack_from("<H", zcp)[0]
    if len(zcp) != 4 + tile_count * 36:
        raise ValueError(f"unexpected zcp table: count={tile_count}, bytes={len(zcp)}")
    tile_ids = fields[2]
    bad_ids = sorted({v for v in tile_ids if v >= tile_count})
    if bad_ids:
        raise ValueError(f"grid references missing zcp records: {bad_ids[:16]}")

    path_points = []
    pth_path = root / "Crypt3.pth"
    if pth_path.exists():
        pth = pth_path.read_bytes()
        count = struct.unpack_from("<H", pth, 0x42)[0]
        if 0x46 + count * 8 != len(pth):
            raise ValueError("unexpected Crypt3.pth layout")
        for i in range(count):
            xr, yr = struct.unpack_from("<II", pth, 0x46 + i * 8)
            x, y = xr / 256.0, yr / 256.0
            ix, iy = int(x), int(y)
            if not (0 <= ix < width and 0 <= iy < height):
                raise ValueError(f"path point {i} outside grid: {x},{y}")
            cell = cells[iy * width + ix]
            path_points.append({"index": i, "x": x, "y": y,
                                "cell_fields": list(cell),
                                "field0_is_zero": cell[0] == 0})

    c0 = fields[0]
    unique0 = sorted(set(c0))
    def status_color(v: int) -> tuple[int,int,int]:
        if v == 0: return (238, 238, 238)
        if v == 2: return (35, 40, 46)
        if v == 1: return (220, 170, 65)
        return ((v * 53) & 255, (v * 97) & 255, (v * 193) & 255)
    write_bmp(root / "Crypt3_grid_field0.bmp", width, height,
              [status_color(v) for v in c0])

    tile_rgb = []
    for v in tile_ids:
        tile_rgb.append(((v * 73 + 37) & 255, (v * 151 + 91) & 255,
                         (v * 199 + 17) & 255))
    write_bmp(root / "Crypt3_grid_tile_ids.bmp", width, height, tile_rgb)

    aux = fields[1]
    lo, hi = min(aux), max(aux)
    span = max(1, hi - lo)
    write_bmp(root / "Crypt3_grid_field1.bmp", width, height,
              [((v - lo) * 255 // span,) * 3 for v in aux])

    report = {
        "zone": "Crypt3",
        "grid": {"width": width, "height": height, "header_bytes": 132,
                 "bytes_per_cell": 6, "cell_layout": ["u16_field0", "u16_field1", "u16_field2"]},
        "zcp": {"record_count": tile_count, "record_bytes": 36,
                "referenced_id_min": min(tile_ids), "referenced_id_max": max(tile_ids),
                "all_grid_ids_in_range": True},
        "field0": {"unique_values": unique0,
                   "histogram": {str(k): v for k, v in sorted(collections.Counter(c0).items())}},
        "field1": {"min": lo, "max": hi,
                   "histogram_top_20": collections.Counter(aux).most_common(20)},
        "field2": {"unique_ids": len(set(tile_ids)),
                   "histogram_top_30": collections.Counter(tile_ids).most_common(30)},
        "umbra_keth_path": {"point_count": len(path_points),
                            "all_points_field0_zero": bool(path_points) and all(p["field0_is_zero"] for p in path_points),
                            "points": path_points},
        "interpretation": {
            "field_semantics": "unassigned; exported as raw values",
            "evidence": "all decoded UmbraKeth path points map to grid cells with field0 == 0; field2 values all index existing 36-byte zcp records",
            "warning": "this export is a decoded grid diagnostic, not yet a reconstructed 3D mesh or proof of collision semantics"
        }
    }
    out = root / "Crypt3_grid_analysis.json"
    out.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(f"Crypt3 grid: {width}x{height}, {len(cells)} cells, {tile_count} zcp records")
    print("Field 0 histogram:", report["field0"]["histogram"])
    print("Field 2:", len(set(tile_ids)), "unique tile IDs; max", max(tile_ids))
    print("UmbraKeth path:", len(path_points), "points; all field0==0:", report["umbra_keth_path"]["all_points_field0_zero"])
    print("Exported field0, field1, tile-ID BMP previews and Crypt3_grid_analysis.json")

if __name__ == "__main__":
    main()
