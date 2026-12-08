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

SLOTS = (61,)  # goblin NPC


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
    # Animated meshes store one XYZ coordinate block per geometry frame.
    # Export the first pose, but skip every frame before the UV and face tables.
    all_coords = struct.unpack_from("<" + "h" * (coord_count * geometry_frames), record, p)
    p += coord_count * 2 * geometry_frames
    animation_frames = [
        [all_coords[frame * coord_count + i:frame * coord_count + i + 3]
         for i in range(0, coord_count, 3)]
        for frame in range(geometry_frames)
    ]
    vertices = animation_frames[0]

    # UV values are little-endian unsigned 8.8 fixed-point pairs.
    uvs = struct.unpack_from("<" + "I" * uv_count, record, p)
    p += uv_count * 4

    raw_faces = [struct.unpack_from("<6H", record, p + i * 12) for i in range(face_count)]
    p += face_count * 12

    texture_frame_count, = struct.unpack_from("<H", record, p)
    p += 2
    width, height = struct.unpack_from("<HH", record, p)
    p += 4
    if texture_frame_count < 1 or not width or not height or width > 256 or height > 256:
        raise ValueError(f"slot {slot}: invalid texture header")
    pixel_count = width * height
    if p + pixel_count * 2 * texture_frame_count > len(record):
        raise ValueError(f"slot {slot}: texture payload exceeds record")
    pixels = struct.unpack_from("<" + "H" * pixel_count, record, p)
    if max(pixels) > 0x0FFF:
        raise ValueError(f"slot {slot}: texture words exceed the RGB444 payload range")

    faces = []
    for face_no, (a, b, c, ua, ub, uc) in enumerate(raw_faces):
        if max(a, b, c) >= vertex_count:
            raise ValueError(f"slot {slot}: face {face_no} has invalid vertex index")
        if max(ua, ub, uc) >= uv_count:
            raise ValueError(f"slot {slot}: face {face_no} has invalid UV index")
        corners = []
        for vertex_index, uv_index in ((a, ua), (b, ub), (c, uc)):
            packed_uv = uvs[uv_index]
            u_raw = packed_uv & 0xFFFF
            v_raw = (packed_uv >> 16) & 0xFFFF
            corners.extend((vertex_index, u_raw, v_raw))
        faces.append(corners)

    if not faces:
        raise ValueError(f"slot {slot}: no triangles exported")
    return {
        "slot": slot, "offset": offset, "size": size,
        "geometry_frames": geometry_frames, "unknown_header": [unknown0, unknown6],
        "vertices": vertices, "animation_frames": animation_frames, "faces": faces,
        "texture_frame_count": texture_frame_count,
        "width": width, "height": height, "pixels": pixels,
        "uv_raw_range": [
            min(v & 0xFFFF for v in uvs), max(v & 0xFFFF for v in uvs),
            min((v >> 16) & 0xFFFF for v in uvs), max((v >> 16) & 0xFFFF for v in uvs)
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
    names = {61: "goblin"}
    out = Path("source_bundle/host/step165")
    out.mkdir(parents=True, exist_ok=True)

    h = [
        "#ifndef SHADOWKEY_VIEWER_MODEL_DATA_H",
        "#define SHADOWKEY_VIEWER_MODEL_DATA_H",
        "struct TModelVertex { TInt x; TInt y; TInt z; };",
        "struct TModelFace { TInt a; TInt u0; TInt v0; TInt b; TInt u1; TInt v1; TInt c; TInt u2; TInt v2; };",
        "struct TModelData { const TModelVertex* vertices; TInt vertexCount; const TModelFace* faces; TInt faceCount; const TUint16* texture; TInt textureWidth; TInt textureHeight; const TModelVertex* animationFrames; TInt animationFrameCount; const char* name; };"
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
        h.append(f"static const TModelVertex KAnimation_{name}[] = {{")
        for pose in model["animation_frames"]:
            for x, y, z in pose:
                h.append(f"    {{{x}, {y}, {z}}},")
        h.append("};")
        emit_array(h, "TUint16", f"KTexture_{name}", model["pixels"], 12)

    h.append("static const TModelData KModels[] = {")
    for model in models:
        name = names[model["slot"]]
        h.append(
            f'    {{KVertices_{name}, {len(model["vertices"])}, KFaces_{name}, '
            f'{len(model["faces"])}, KTexture_{name}, {model["width"]}, '
            f'{model["height"]}, KAnimation_{name}, {model["geometry_frames"]}, "{name}"}},'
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
        "format": "faces=(vertexA,vertexB,vertexC,uvA,uvB,uvC); UV little-endian 8.8; texture RGB444 in 16-bit words; 0xF0F transparent key"
    } for model in models]
    (out / "model_manifest.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
