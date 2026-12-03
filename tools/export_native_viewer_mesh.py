#!/usr/bin/env python3
"""Export candidate Shadowkey meshes and embedded RGB444 textures.

The first index stream uses a repeating coordinate-table mapping (index modulo
coordinate vertex count), retained from the earlier bottle geometry validation.
The second stream selects entries from the two UV component tables. This remains
a candidate interpretation pending comparison with the original engine.
"""
import json, struct, sys
from pathlib import Path

SLOTS = (4, 5, 6)  # bottle, sbarrel, pinetree in models.txt

def read_model(data, idx_data, slot):
    count = struct.unpack_from("<I", idx_data)[0]
    if len(idx_data) != 4 + count * 8:
        raise ValueError("models.idx count/size mismatch")
    if slot >= count:
        raise ValueError(f"slot {slot} outside models.idx")
    offset, size = struct.unpack_from("<II", idx_data, 4 + slot * 8)
    end = offset + size
    if end > len(data):
        raise ValueError(f"slot {slot} extends beyond models.huge")
    header = struct.unpack_from("<7H", data, offset)
    vertex_count, uv_count, triangle_count, coord_count = header[2:6]
    if not vertex_count or coord_count != vertex_count * 3:
        raise ValueError(f"slot {slot}: unsupported coordinate header {header}")
    p = offset + 14
    coords = struct.unpack_from("<" + "h" * coord_count, data, p)
    p += coord_count * 2
    uv_a = struct.unpack_from(">" + "H" * uv_count, data, p)
    p += uv_count * 2
    uv_b = struct.unpack_from(">" + "H" * uv_count, data, p)
    p += uv_count * 2
    ix_a = struct.unpack_from("<" + "H" * (triangle_count * 3), data, p)
    p += triangle_count * 6
    ix_b = struct.unpack_from("<" + "H" * (triangle_count * 3), data, p)
    p += triangle_count * 6
    tex_type, width, height = struct.unpack_from("<3H", data, p)
    p += 6
    if not width or not height or width > 256 or height > 256:
        raise ValueError(f"slot {slot}: invalid texture dimensions {width}x{height}")
    if p + width * height * 2 > end:
        raise ValueError(f"slot {slot}: texture payload exceeds record")
    pixels = struct.unpack_from("<" + "H" * (width * height), data, p)
    if max(pixels) > 0xFFF:
        raise ValueError(f"slot {slot}: pixel data is not RGB444 candidate")
    # Structural evidence: stream A stays within the coordinate payload
    # (0..coord_count-1), while stream B stays within the UV tables
    # (0..uv_count-1). Treat them as paired position/UV indices, not as two
    # independent triangle lists. Position indices still use the previously
    # device-validated modulo mapping until the coordinate addressing is proven.
    if max(ix_a) >= coord_count:
        raise ValueError(f"slot {slot}: position index exceeds coordinate payload")
    if max(ix_b) >= uv_count:
        raise ValueError(f"slot {slot}: UV index exceeds UV tables")
    faces = []
    for i in range(0, len(ix_a), 3):
        corners = []
        for k in range(3):
            position_index = ix_a[i + k] % vertex_count
            uv_index = ix_b[i + k]
            corners.extend((position_index, uv_a[uv_index], uv_b[uv_index]))
        faces.append(corners)
    if not faces:
        raise ValueError(f"slot {slot}: no triangles exported")
    return {
        "slot": slot, "offset": offset, "size": size, "header": header,
        "vertices": [coords[i:i+3] for i in range(0, len(coords), 3)],
        "faces": faces, "texture_type": tex_type, "width": width,
        "height": height, "pixels": pixels, "uv_max": [max(uv_a), max(uv_b)]
    }

def emit_array(lines, ctype, name, values, per_line=12):
    lines.append(f"static const {ctype} {name}[] = {{")
    for i in range(0, len(values), per_line):
        lines.append("    " + ", ".join(str(x) for x in values[i:i+per_line]) + ",")
    lines.append("};")

def main():
    if len(sys.argv) != 2:
        raise SystemExit("usage: export_native_viewer_mesh.py ZONE_DIRECTORY")
    zone = Path(sys.argv[1])
    data = (zone / "models.huge").read_bytes()
    idx_data = (zone / "models.idx").read_bytes()
    models = [read_model(data, idx_data, s) for s in SLOTS]
    names = {4: "bottle", 5: "sbarrel", 6: "pinetree"}
    out = Path("source_bundle/host/step165")
    out.mkdir(parents=True, exist_ok=True)
    h = [
        "#ifndef SHADOWKEY_VIEWER_MODEL_DATA_H",
        "#define SHADOWKEY_VIEWER_MODEL_DATA_H",
        "struct TModelVertex { TInt x; TInt y; TInt z; };",
        "struct TModelFace { TInt a; TInt u0; TInt v0; TInt b; TInt u1; TInt v1; TInt c; TInt u2; TInt v2; };",
        "struct TModelData { const TModelVertex* vertices; TInt vertexCount; const TModelFace* faces; TInt faceCount; const TUint16* texture; TInt textureWidth; TInt textureHeight; const char* name; };"
    ]
    for m in models:
        n = names[m["slot"]]
        h.append(f"static const TModelVertex KVertices_{n}[] = {{")
        for x,y,z in m["vertices"]:
            h.append(f"    {{{x}, {y}, {z}}},")
        h.append("};")
        h.append(f"static const TModelFace KFaces_{n}[] = {{")
        for f in m["faces"]:
            h.append("    {" + ", ".join(map(str, f)) + "},")
        h.append("};")
        emit_array(h, "TUint16", f"KTexture_{n}", m["pixels"], 12)
    h.append("static const TModelData KModels[] = {")
    for m in models:
        n = names[m["slot"]]
        h.append(f'    {{KVertices_{n}, {len(m["vertices"])}, KFaces_{n}, {len(m["faces"])}, KTexture_{n}, {m["width"]}, {m["height"]}, "{n}"}},')
    h.extend(["};", "static const TInt KModelCount = sizeof(KModels) / sizeof(KModels[0]);", "#endif"])
    (out / "model_data.h").write_text("\n".join(h) + "\n", encoding="utf-8")
    report = [{
        "slot": m["slot"], "name": names[m["slot"]], "record_offset": m["offset"],
        "record_size": m["size"], "header_u16": list(m["header"]),
        "vertices": len(m["vertices"]), "faces_exported": len(m["faces"]),
        "texture": [m["width"], m["height"]], "texture_type": m["texture_type"],
        "uv_max": m["uv_max"], "pixel_word_range": [min(m["pixels"]), max(m["pixels"])],
        "index_mapping": "paired streams: A addresses coordinate payload and B indexes parallel U/V tables; position modulo mapping retained from geometry baseline"
    } for m in models]
    (out / "model_manifest.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps(report, indent=2))

if __name__ == "__main__":
    main()
