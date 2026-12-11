#!/usr/bin/env python3
"""Export Crypt3 static 3D prop meshes and their original entity placements.

Only explicit script-to-model mappings are accepted. Coordinates and yaw are
preserved as signed 8.8 values divided by 256. Sprite-only props and creatures
are reported as skipped rather than guessed or substituted.
"""
from __future__ import annotations
import json
import struct
import sys
from pathlib import Path

# Entity script path/name -> model filename in Crypt3_models.txt.
SCRIPT_MODEL = {
    "barrel": "sbarrel.bin",
    "empty_chest": "chest_closed.bin",
    "!empty_chest": "chest_closed.bin",
    "cryptsh3\\brazierp.s": "brazier.bin",
    "cryptsh3\\brazierl.s": "brazier.bin",
    "urn": "urn.bin",
    "ironmaiden": "ironmaiden.bin",
    "crate": "crate.bin",
    "darkchest": "darkchest.bin",
    "aletap": "aletap.bin",
}
SCALE = 256.0


def read_model(data: bytes, idx_data: bytes, slot: int):
    count = struct.unpack_from("<I", idx_data)[0]
    if len(idx_data) != 4 + count * 8 or slot >= count:
        raise ValueError(f"invalid models.idx or slot {slot}")
    offset, size = struct.unpack_from("<II", idx_data, 4 + slot * 8)
    record = data[offset:offset + size]
    if len(record) != size or size < 24:
        raise ValueError(f"slot {slot}: invalid record bounds")
    _, geometry_frames, vertex_count, uv_count, face_count, coord_count, _ = struct.unpack_from("<7H", record)
    if not vertex_count or coord_count != vertex_count * 3 or geometry_frames < 1:
        raise ValueError(f"slot {slot}: invalid geometry header")
    p = 14
    all_coords = struct.unpack_from("<" + "h" * (coord_count * geometry_frames), record, p)
    p += coord_count * 2 * geometry_frames
    vertices = [all_coords[i:i + 3] for i in range(0, coord_count, 3)]
    uvs = struct.unpack_from("<" + "I" * uv_count, record, p)
    p += uv_count * 4
    raw_faces = [struct.unpack_from("<6H", record, p + i * 12) for i in range(face_count)]
    p += face_count * 12
    texture_frames, = struct.unpack_from("<H", record, p)
    p += 2
    width, height = struct.unpack_from("<HH", record, p)
    p += 4
    if not texture_frames or not width or not height or width > 256 or height > 256:
        raise ValueError(f"slot {slot}: invalid texture header")
    if p + width * height * 2 * texture_frames > len(record):
        raise ValueError(f"slot {slot}: texture data exceeds record")
    pixels = struct.unpack_from("<" + "H" * (width * height), record, p)
    if max(pixels) > 0x0FFF:
        raise ValueError(f"slot {slot}: non-RGB444 texture values")
    faces = []
    for face_no, (a, b, c, ua, ub, uc) in enumerate(raw_faces):
        if max(a, b, c) >= vertex_count or max(ua, ub, uc) >= uv_count:
            raise ValueError(f"slot {slot}: invalid face index {face_no}")
        corners = []
        for vi, ui in ((a, ua), (b, ub), (c, uc)):
            packed = uvs[ui]
            corners.extend((vi, packed & 0xFFFF, (packed >> 16) & 0xFFFF))
        faces.append(corners)
    if not faces:
        raise ValueError(f"slot {slot}: no triangles")
    return {"vertices": vertices, "faces": faces, "pixels": pixels,
            "width": width, "height": height, "frames": geometry_frames,
            "offset": offset, "size": size}


def cstr(data: bytes) -> str:
    return data.split(bytes([0]), 1)[0].decode("ascii", "replace")


def parse_models(path: Path):
    result = {}
    for line in path.read_text(encoding="utf-8-sig").splitlines():
        fields = line.split()
        if len(fields) < 5:
            continue
        slot, kind, width, height = map(int, fields[:4])
        result[fields[4].lower()] = {"slot": slot, "kind": kind,
                                     "width": width, "height": height}
    return result


def emit_array(out, ctype: str, name: str, values, per_line: int = 12):
    out.append(f"static const {ctype} {name}[] = {{")
    for i in range(0, len(values), per_line):
        out.append("    " + ", ".join(str(v) for v in values[i:i + per_line]) + ",")
    out.append("};")


def main():
    if len(sys.argv) != 2:
        raise SystemExit("usage: export_native_crypt3_props.py ZONE_DIRECTORY")
    zone = Path(sys.argv[1])
    models = parse_models(zone / "Crypt3_models.txt")
    idx_data = (zone / "models.idx").read_bytes()
    model_data = (zone / "models.huge").read_bytes()
    ent = (zone / "Crypt3.ent").read_bytes()
    count = struct.unpack_from("<I", ent)[0]
    if len(ent) != 4 + count * 72:
        raise ValueError("Crypt3.ent is not a count + 72-byte record table")

    selected = {}
    placements = []
    skipped = {}
    seen = set()
    for i in range(count):
        rec = ent[4 + i * 72:4 + (i + 1) * 72]
        script = cstr(rec[40:72]).lower()
        model_file = SCRIPT_MODEL.get(script)
        if not model_file:
            skipped[script] = skipped.get(script, 0) + 1
            continue
        info = models.get(model_file.lower())
        if not info:
            raise ValueError(f"script {script} maps to missing model {model_file}")
        if info["kind"] != 2:
            skipped[script] = skipped.get(script, 0) + 1
            continue
        slot = info["slot"]
        if slot not in selected:
            selected[slot] = (model_file, read_model(model_data, idx_data, slot))
        x, y, z = struct.unpack_from("<iii", rec, 0)
        yaw = struct.unpack_from("<i", rec, 20)[0]
        key = (slot, x, y, z)
        if key in seen:
            continue
        seen.add(key)
        # Step216: relocate the ale tap (entity 100) to the player-verified position.
        if script == "aletap" and i == 100:
            x = round(53.4 * SCALE)
            y = round(113.3 * SCALE)
        placements.append({"entity": i, "script": script, "model": model_file,
                           "slot": slot, "x": x / SCALE, "y": y / SCALE,
                           "z": z / SCALE, "yaw": yaw / SCALE})

    slots = sorted(selected)
    slot_to_index = {slot: i for i, slot in enumerate(slots)}
    h = ["// Generated from original Crypt3 resources; do not edit.",
         "#ifndef SHADOWKEY_CRYPT3_PROP_DATA_H",
         "#define SHADOWKEY_CRYPT3_PROP_DATA_H"]
    for slot in slots:
        name, model = selected[slot]
        symbol = f"Crypt3Prop{slot}"
        h.append(f"static const TModelVertex KVertices_{symbol}[] = {{")
        h.extend(f"    {{{x}, {y}, {z}}}," for x, y, z in model["vertices"])
        h.append("};")
        h.append(f"static const TModelFace KFaces_{symbol}[] = {{")
        h.extend("    {" + ", ".join(map(str, face)) + "}," for face in model["faces"])
        h.append("};")
        emit_array(h, "TUint16", f"KTexture_{symbol}", model["pixels"])
        h.append(f"static const TModelData KModel_{symbol} = "
                 f"{{KVertices_{symbol}, {len(model['vertices'])}, "
                 f"KFaces_{symbol}, {len(model['faces'])}, KTexture_{symbol}, "
                 f"{model['width']}, {model['height']}, KVertices_{symbol}, 1, "
                 f'"{name[:-4]}"}};')
    h.append("static const TModelData KCrypt3PropModels[] = {")
    h.extend(f"    KModel_Crypt3Prop{slot}," for slot in slots)
    h.append("};")
    h.append("struct TCrypt3PropPlacement { TInt modelIndex; TReal x; TReal y; TReal z; TReal yaw; };")
    h.append("static const TCrypt3PropPlacement KCrypt3PropPlacements[] = {")
    for p in placements:
        h.append(f"    {{{slot_to_index[p['slot']]}, {p['x']:.6f}, {p['y']:.6f}, "
                 f"{p['z']:.6f}, {p['yaw']:.6f}}},")
    h.extend(["};",
              "static const TInt KCrypt3PropCount = sizeof(KCrypt3PropPlacements) / sizeof(KCrypt3PropPlacements[0]);",
              "#endif"])
    out_dir = Path("source_bundle/host/step189")
    out_dir.mkdir(parents=True, exist_ok=True)
    (out_dir / "crypt3_prop_data.h").write_text("\n".join(h) + "\n", encoding="ascii")
    manifest = {
        "zone": "Crypt3", "entity_records": count,
        "exported_prop_models": [{"slot": s, "file": selected[s][0],
                                  "vertices": len(selected[s][1]["vertices"]),
                                  "faces": len(selected[s][1]["faces"]),
                                  "texture": [selected[s][1]["width"], selected[s][1]["height"]]}
                                 for s in slots],
        "placement_count": len(placements), "placements": placements,
        "skipped_script_counts": skipped,
        "coordinate_scale": "signed 8.8 fixed point divided by 256",
        "yaw_scale": "signed 8.8 candidate divided by 256; angle convention still requires validation",
    }
    (out_dir / "crypt3_prop_manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")
    print(json.dumps({"entity_records": count, "prop_models": manifest["exported_prop_models"],
                      "placement_count": len(placements), "skipped_script_counts": skipped}, indent=2))


if __name__ == "__main__":
    main()
