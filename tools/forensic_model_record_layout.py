#!/usr/bin/env python3
"""Forensic report for candidate Shadowkey model-record layout."""
import json, struct, sys
from pathlib import Path

def main():
    zone = Path(sys.argv[1])
    data = (zone / "models.huge").read_bytes()
    idx = (zone / "models.idx").read_bytes()
    models_txt = (zone / "models.txt").read_text(errors="replace").splitlines()
    names = {4: "bottle", 5: "sbarrel", 6: "pinetree"}
    report = []
    count = struct.unpack_from("<I", idx)[0]
    for slot, name in names.items():
        off, size = struct.unpack_from("<II", idx, 4 + slot * 8)
        rec = data[off:off+size]
        fields = models_txt[slot].split()
        declared = [int(fields[2]), int(fields[3])]
        header = struct.unpack_from("<7H", rec)
        vcount, uvcount, tricount, coordcount = header[2:6]
        cursor = 14 + coordcount * 2
        uv_a_off = cursor
        uv_a = struct.unpack_from(">" + "H"*uvcount, rec, cursor)
        cursor += uvcount * 2
        uv_b_off = cursor
        uv_b = struct.unpack_from(">" + "H"*uvcount, rec, cursor)
        cursor += uvcount * 2
        ia_off = cursor
        ia = struct.unpack_from("<" + "H"*(tricount*3), rec, cursor)
        cursor += tricount * 6
        ib_off = cursor
        ib = struct.unpack_from("<" + "H"*(tricount*3), rec, cursor)
        cursor += tricount * 6
        # Locate occurrences of declared dimensions and the currently decoded
        # dimensions in both byte orders throughout the entire record.
        searches = set()
        for w, h in (tuple(declared), (64,64), (16,16), (32,32), (128,128), (160,160)):
            for endian in ("<", ">"):
                needle = struct.pack(endian+"HH", w, h)
                pos = 0
                while True:
                    pos = rec.find(needle, pos)
                    if pos < 0: break
                    searches.add((pos, endian, w, h))
                    pos += 1
        dim_hits = [{"relative_offset":p,"endian":e,"width":w,"height":h,
                     "context_hex":rec[max(0,p-12):p+20].hex()}
                    for p,e,w,h in sorted(searches)]
        coords = struct.unpack_from("<" + "h"*coordcount, rec, 14)
        invalid_a = [i for i,v in enumerate(ia) if v >= vcount]
        invalid_b = [i for i,v in enumerate(ib) if v >= uvcount]
        tri_rows = [[ia[i:i+3], ib[i:i+3]] for i in range(0,len(ia),3)]
        uv_pairs = list(zip(uv_a, uv_b))
        tex_header = struct.unpack_from("<3H", rec, cursor)
        report.append({
            "slot":slot,"name":name,"record_offset":off,"record_size":size,
            "models_txt_fields":fields,"declared_texture_dimensions":declared,
            "header_u16":header,"computed_offsets":{
                "coords":14,"uv_a":uv_a_off,"uv_b":uv_b_off,
                "indices_a":ia_off,"indices_b":ib_off,"post_indices":cursor},
            "uv_a_range":[min(uv_a),max(uv_a)],"uv_b_range":[min(uv_b),max(uv_b)],
            "uv_a_first_24":list(uv_a[:24]),"uv_b_first_24":list(uv_b[:24]),
            "indices_a_first_24":list(ia[:24]),"indices_b_first_24":list(ib[:24]),
            "indices_a_stats":{"min":min(ia),"max":max(ia),"unique":len(set(ia)),
                                "histogram":{str(k):ia.count(k) for k in sorted(set(ia))},
                                "invalid_for_vertex_count":invalid_a},
            "indices_b_stats":{"min":min(ib),"max":max(ib),"unique":len(set(ib)),
                                "histogram":{str(k):ib.count(k) for k in sorted(set(ib))},
                                "invalid_for_uv_count":invalid_b},
            "all_triangle_stream_pairs":tri_rows,
            "coordinate_triplets":[list(coords[i:i+3]) for i in range(0,len(coords),3)],
            "uv_pairs_first_40":[list(x) for x in uv_pairs[:40]],
            "computed_texture_header_le":list(tex_header),
            "dimension_occurrences":dim_hits,
            "record_tail_hex":rec[max(0,cursor-32):].hex()
        })
    print(json.dumps(report,indent=2))

if __name__ == "__main__":
    main()
