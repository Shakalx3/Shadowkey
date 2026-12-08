#!/usr/bin/env python3
"""Export the wolf with the same UV/index reconstruction that rendered the
bottle, barrel and pine tree correctly.

The successful path treats the two big-endian UV component arrays as U/V
tables and the two little-endian index arrays as independent triangle lists.
Each stream is rendered independently; UVs are attached by corner ordinal.
Animated coordinate frames are skipped after extracting the first pose.
"""
import json
import struct
import sys
from pathlib import Path

SLOTS = (68,)  # wolf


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
    header = struct.unpack_from("<7H", record, 0)
    unknown0, geometry_frames, vertex_count, uv_count, triangle_count, coord_count, unknown6 = header
    if not vertex_count or coord_count != vertex_count * 3:
        raise ValueError(f"slot {slot}: invalid coordinate header {header}")
    if geometry_frames < 1:
        raise ValueError(f"slot {slot}: zero geometry frames")

    p = 14
    # Preserve the original wolf geometry decoder from the first working
    # wolf build: interleaved XYZ vertices and one (A,B,C,UA,UB,UC)
    # record per triangle. Do not split position indices into two streams,
    # duplicate triangles, or apply modulo remapping.
    coords = struct.unpack_from("<" + "h" * coord_count, record, p)
    p += coord_count * 2 * geometry_frames
    vertices = [coords[i:i + 3] for i in range(0, coord_count, 3)]

    # Keep the proven component-table texture decoding, but attach UV values
    # by triangle-corner order. Position topology remains exactly as in the
    # first wolf build.
    uv_a = struct.unpack_from(">" + "H" * (uv_count * 2), record, p)
    p += uv_count * 4
    uv_b = struct.unpack_from(">" + "H" * (uv_count * 2), record, p)
    p += uv_count * 4

    raw_faces = [
        struct.unpack_from("<6H", record, p + face_no * 12)
        for face_no in range(triangle_count)
    ]
    p += triangle_count * 12

    texture_type, width, height = struct.unpack_from("<3H", record, p)
    p += 6
    if not width or not height or width > 256 or height > 256:
        raise ValueError(f"slot {slot}: invalid texture dimensions {width}x{height}")
    if p + width * height * 2 > len(record):
        raise ValueError(f"slot {slot}: first texture frame exceeds record")
    pixels = struct.unpack_from("<" + "H" * (width * height), record, p)
    if max(pixels) > 0x0FFF:
        raise ValueError(f"slot {slot}: texture words are not RGB444")

    faces = []
    for face_no, (a, b, c, _ua, _ub, _uc) in enumerate(raw_faces):
        if max(a, b, c) >= vertex_count:
            raise ValueError(
                f"slot {slot}: face {face_no} has invalid vertex index "
                f"({a}, {b}, {c}) for {vertex_count} vertices"
            )
        corners = []
        for corner_no, vertex_index in enumerate((a, b, c)):
            corner = face_no * 3 + corner_no
            if corner >= len(uv_a) or corner >= len(uv_b):
                raise ValueError(f"slot {slot}: UV corner {corner} outside component arrays")
            corners.extend((vertex_index, uv_a[corner], uv_b[corner]))
        faces.append(corners)

    if not faces:
        raise ValueError(f"slot {slot}: no triangles exported")
    return {
        "slot": slot, "offset": offset, "size": size,
        "header": list(header), "geometry_frames": geometry_frames,
        "vertices": vertices, "faces": faces,
        "texture_type": texture_type, "width": width, "height": height,
        "pixels": pixels, "uv_max": [max(uv_u), max(uv_v)],
        "transparent_pixels": sum(1 for value in pixels if value == 0x0F0F),
        "index_mapping": "big-endian U/V tables; little-endian stream A is a component-plane vertex reference reduced modulo vertex_count; stream B directly selects UV entry"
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
    names = {68: "wolf"}
    out = Path("source_bundle/host/step165")
    out.mkdir(parents=True, exist_ok=True)

    h = [
        "#ifndef SHADOWKEY_VIEWER_MODEL_DATA_H",
        "#define SHADOWKEY_VIEWER_MODEL_DATA_H",
        "struct TModelVertex { TInt x; TInt y; TInt z; };",
        "struct TModelFace { TInt a; TInt u0; TInt v0; TInt b; TInt u1; TInt v1; TInt c; TInt u2; TInt v2; };",
        "struct TModelData { const TModelVertex* vertices; TInt vertexCount; const TModelFace* faces; TInt faceCount; const TUint16* texture; TInt textureWidth; TInt textureHeight; TInt uvMaxU; TInt uvMaxV; const char* name; };"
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
            f'{model["height"]}, {model["uv_max"][0]}, {model["uv_max"][1]}, "{name}"}},'
        )
    h.extend(["};", "static const TInt KModelCount = sizeof(KModels) / sizeof(KModels[0]);", "#endif"])
    (out / "model_data.h").write_text("\n".join(h) + "\n", encoding="utf-8")

    report = [{
        "slot": model["slot"], "name": names[model["slot"]],
        "record_offset": model["offset"], "record_size": model["size"],
        "header_u16": model["header"], "geometry_frames": model["geometry_frames"],
        "vertices": len(model["vertices"]), "faces_exported": len(model["faces"]),
        "texture": [model["width"], model["height"]],
        "texture_type": model["texture_type"], "uv_max": model["uv_max"],
        "transparent_pixels_first_frame": model["transparent_pixels"],
        "index_mapping": model["index_mapping"]
    } for model in models]
    (out / "model_manifest.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
