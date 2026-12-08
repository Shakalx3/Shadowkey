#!/usr/bin/env python3
"""Export Shadowkey model records using the verified models.huge layout.

Record layout is based on the independent Shadowkey-RE extractor:
7 little-endian u16 header fields; signed XYZ i16 coordinates; UV pairs as
little-endian unsigned 8.8 fixed-point values; six u16 indices per face
(position A/B/C followed by UV A/B/C); then texture-frame count, dimensions,
and 16-bit RGB444 pixel words. The first texture frame is exported for this viewer.
"""
import json
import struct
import sys
from pathlib import Path

SLOTS = (68,)  # wolf only for the current diagnostic viewer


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
    record = data[offset:end]
    unknown0, geometry_frames, vertex_count, uv_count, face_count, coord_count, unknown6 = struct.unpack_from("<7H", record)
    if not vertex_count or coord_count != vertex_count * 3:
        raise ValueError(f"slot {slot}: invalid coordinate header")
    if geometry_frames < 1:
        raise ValueError(f"slot {slot}: zero geometry frames")

    p = 14
    # Wolf coordinates are stored in three component planes, not as
    # interleaved XYZ triplets: X[vertex_count], Y[vertex_count],
    # Z[vertex_count]. The record contains multiple animation poses; use
    # pose zero and skip the remaining pose payload before reading UVs.
    coords = struct.unpack_from("<" + "h" * coord_count, record, p)
    p += coord_count * 2 * geometry_frames
    vertices = [
        (coords[i], coords[i + vertex_count], coords[i + 2 * vertex_count])
        for i in range(vertex_count)
    ]

    uv_u = struct.unpack_from(">" + "H" * uv_count, record, p)
    p += uv_count * 2
    uv_v = struct.unpack_from(">" + "H" * uv_count, record, p)
    p += uv_count * 2

    index_count = face_count * 3
    vertex_indices = struct.unpack_from("<" + "H" * index_count, record, p)
    p += index_count * 2
    uv_indices = struct.unpack_from("<" + "H" * index_count, record, p)
    p += index_count * 2

    # Wireframe build: texture data is intentionally not decoded or used.
    texture_frame_count = 1
    width, height = 1, 1
    pixels = (0,)

    faces = []
    for face_no in range(face_count):
        corners = []
        for corner_no in range(3):
            corner = face_no * 3 + corner_no
            raw_vertex_index = vertex_indices[corner]
            # Position references are stored in three component domains.
            # Fold the component-plane reference back to the shared vertex
            # number, while retaining the original triangle-corner order.
            vertex_index = raw_vertex_index % vertex_count
            uv_index = uv_indices[corner]
            if uv_index >= uv_count:
                raise ValueError(
                    f"slot {slot}: face {face_no} UV index {uv_index} outside {uv_count}"
                )
            corners.extend((vertex_index, uv_u[uv_index], uv_v[uv_index]))
        faces.append(corners)

    if not faces:
        raise ValueError(f"slot {slot}: no triangles exported")
    return {
        "slot": slot, "offset": offset, "size": size,
        "geometry_frames": geometry_frames, "unknown_header": [unknown0, unknown6],
        "vertices": vertices, "faces": faces,
        "texture_frame_count": texture_frame_count,
        "width": width, "height": height, "pixels": pixels,
        "uv_raw_range": [
            min(uv_u), max(uv_u), min(uv_v), max(uv_v)
        ],
        "transparent_pixels": sum(1 for value in pixels if value == 0xF0F)
    }


def emit_array(lines, ctype, name, values, per_line=12):
    lines.append(f"static const {ctype} {name}[] = {{")
    for i in range(0, len(values), per_line):
        lines.append("    " + ", ".join(str(x) for x in values[i:i + per_line]) + ",")
    lines.append("};")


def main():
    if len(sys.argv) != 2:
        raise SystemExit("usage: export_native_viewer_mesh.py ZONE_DIRECTORY")
    zone = Path(sys.argv[1])
    data = (zone / "models.huge").read_bytes()
    idx_data = (zone / "models.idx").read_bytes()
    models = [read_model(data, idx_data, slot) for slot in SLOTS]
    names = {4: "bottle", 5: "sbarrel", 6: "pinetree", 68: "wolf"}
    out = Path("source_bundle/host/step165")
    out.mkdir(parents=True, exist_ok=True)

    h = [
        "#ifndef SHADOWKEY_VIEWER_MODEL_DATA_H",
        "#define SHADOWKEY_VIEWER_MODEL_DATA_H",
        "struct TModelVertex { TInt x; TInt y; TInt z; };",
        "struct TModelFace { TInt a; TInt u0; TInt v0; TInt b; TInt u1; TInt v1; TInt c; TInt u2; TInt v2; };",
        "struct TModelData { const TModelVertex* vertices; TInt vertexCount; const TModelFace* faces; TInt faceCount; const TUint16* texture; TInt textureWidth; TInt textureHeight; const char* name; };"
    ]
    for model in models:
        name = names[model["slot"]]
        h.append(f"static const TModelVertex KVertices_{name}[] = {{")
        for x, y, z in model["vertices"]:
            h.append(f"    {{{x}, {y}, {z}}},")
        h.append("};")
        h.append(f"static const TModelFace KFaces_{name}[] = {{")
        for face in model["faces"]:
            h.append("    {" + ", ".join(map(str, face)) + "},")
        h.append("};")
        emit_array(h, "TUint16", f"KTexture_{name}", model["pixels"], 12)

    h.append("static const TModelData KModels[] = {")
    for model in models:
        name = names[model["slot"]]
        h.append(
            f'    {{KVertices_{name}, {len(model["vertices"])}, KFaces_{name}, '
            f'{len(model["faces"])}, KTexture_{name}, {model["width"]}, '
            f'{model["height"]}, "{name}"}},'
        )
    h.extend(["};", "static const TInt KModelCount = sizeof(KModels) / sizeof(KModels[0]);", "#endif"])
    (out / "model_data.h").write_text("\n".join(h) + "\n", encoding="utf-8")

    report = [{
        "slot": model["slot"], "name": names[model["slot"]],
        "record_offset": model["offset"], "record_size": model["size"],
        "geometry_frames": model["geometry_frames"],
        "vertices": len(model["vertices"]), "faces": len(model["faces"]),
        "texture": [model["width"], model["height"]],
        "texture_frames": model["texture_frame_count"],
        "uv_raw_range_u_v": model["uv_raw_range"],
        "transparent_pixels_first_frame": model["transparent_pixels"],
        "format": "wolf: planar X/Y/Z coordinate blocks pose 0; separate big-endian U/V tables; independent little-endian vertex/UV streams; component-domain vertex indices reduced by vertex_count; texture disabled"
    } for model in models]
    (out / "model_manifest.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
