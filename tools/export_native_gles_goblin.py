#!/usr/bin/env python3
"""Export the verified Goblin NPC mesh, all geometry poses, UVs and RGB444 texture."""
import json
import struct
import sys
from pathlib import Path

SLOT = 61


def read_model(data, idx_data):
    count = struct.unpack_from("<I", idx_data)[0]
    if len(idx_data) != 4 + count * 8 or SLOT >= count:
        raise ValueError("models.idx count/size mismatch or goblin slot missing")
    offset, size = struct.unpack_from("<II", idx_data, 4 + SLOT * 8)
    record = data[offset:offset + size]
    if len(record) != size:
        raise ValueError("goblin record exceeds models.huge")
    _, geometry_frames, vertex_count, uv_count, face_count, coord_count, _ = struct.unpack_from("<7H", record)
    if not vertex_count or coord_count != vertex_count * 3 or geometry_frames < 1:
        raise ValueError("invalid goblin geometry header")
    p = 14
    raw = struct.unpack_from("<" + "h" * (coord_count * geometry_frames), record, p)
    p += coord_count * 2 * geometry_frames
    frames = [[tuple(raw[f * coord_count + i:f * coord_count + i + 3])
               for i in range(0, coord_count, 3)] for f in range(geometry_frames)]
    uv = struct.unpack_from("<" + "I" * uv_count, record, p)
    p += uv_count * 4
    raw_faces = [struct.unpack_from("<6H", record, p + i * 12) for i in range(face_count)]
    p += face_count * 12
    texture_frames, = struct.unpack_from("<H", record, p)
    p += 2
    width, height = struct.unpack_from("<HH", record, p)
    p += 4
    if not texture_frames or not width or not height or width > 256 or height > 256:
        raise ValueError("invalid goblin texture header")
    pixels = struct.unpack_from("<" + "H" * (width * height), record, p)
    if max(pixels) > 0x0FFF:
        raise ValueError("texture is not RGB444")
    faces = []
    for n, (a, b, c, ua, ub, uc) in enumerate(raw_faces):
        if max(a, b, c) >= vertex_count or max(ua, ub, uc) >= uv_count:
            raise ValueError(f"face {n} has an invalid index")
        corners = []
        for vi, ui in ((a, ua), (b, ub), (c, uc)):
            packed = uv[ui]
            corners.append((vi, packed & 0xFFFF, (packed >> 16) & 0xFFFF))
        faces.append(corners)
    if not faces:
        raise ValueError("goblin has no faces")
    return {"offset": offset, "size": size, "frames": frames, "faces": faces,
            "pixels": pixels, "width": width, "height": height,
            "texture_frames": texture_frames}


def main():
    if len(sys.argv) != 2:
        raise SystemExit("usage: export_native_gles_goblin.py ZONE_DIRECTORY")
    zone = Path(sys.argv[1])
    model = read_model((zone / "models.huge").read_bytes(), (zone / "models.idx").read_bytes())
    out = Path("source_bundle/host/step167")
    out.mkdir(parents=True, exist_ok=True)
    lines = [
        "#ifndef SHADOWKEY_GOBLIN_GLES_MODEL_DATA_H",
        "#define SHADOWKEY_GOBLIN_GLES_MODEL_DATA_H",
        "struct TModelVertex { TInt x; TInt y; TInt z; };",
        "struct TModelCorner { TInt vertex; TInt u; TInt v; };",
        "struct TModelFace { TModelCorner c[3]; };",
        f"static const TInt KGoblinVertexCount = {len(model['frames'][0])};",
        f"static const TInt KGoblinFaceCount = {len(model['faces'])};",
        f"static const TInt KGoblinFrameCount = {len(model['frames'])};",
        f"static const TInt KGoblinTextureWidth = {model['width']};",
        f"static const TInt KGoblinTextureHeight = {model['height']};",
        "static const TModelVertex KGoblinFrames[] = {"
    ]
    for frame in model["frames"]:
        for x, y, z in frame:
            lines.append(f"    {{{x}, {y}, {z}}},")
    lines.append("};")
    lines.append("static const TModelFace KGoblinFaces[] = {")
    for face in model["faces"]:
        lines.append("    {{{" + "}, {".join(f"{v}, {u}, {t}" for v, u, t in face) + "}}},")
    lines.append("};")
    lines.append("static const TUint16 KGoblinTextureRGB444[] = {")
    for i in range(0, len(model["pixels"]), 12):
        lines.append("    " + ", ".join(str(v) for v in model["pixels"][i:i+12]) + ",")
    lines += ["};", "#endif"]
    (out / "goblin_model_data.h").write_text("\n".join(lines) + "\n", encoding="utf-8")
    manifest = {
        "name": "goblin", "slot": SLOT, "record_offset": model["offset"],
        "record_size": model["size"], "vertices": len(model["frames"][0]),
        "faces": len(model["faces"]), "geometry_frames": len(model["frames"]),
        "texture": [model["width"], model["height"]],
        "texture_frames": model["texture_frames"],
        "uv_format": "little-endian unsigned 8.8", "texture_format": "RGB444; 0xF0F transparent"
    }
    (out / "goblin_manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
    print(json.dumps(manifest, indent=2))


if __name__ == "__main__":
    main()
