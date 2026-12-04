# SPDX-License-Identifier: GPL-3.0-or-later
"""Layers of the four-layer shader (23) whose coordinates hardly move: the blocky door frames.

In Undermine's goblin buildings, some batches of the four-layer shader carry for one layer a coordinate that is constant over
the whole batch (a spot of a trim sheet, here 0.005 of the sheet where the first layer's coordinates span 1): read as it is,
a few texels are magnified a hundredfold and show as hand-sized blocks (the pale door frame edges and pillars shared by three
buildings: layers metalpiece_01, metalpiece_02 and sheetmetal_trim_01). programs/MapObjPixel.hlsl reads the average of the spot
instead where a layer's coordinate moves under 3 % of the first layer's. This lists the batches concerned (a layer of weight
over 0.1 whose coordinates span under 3 % of the first layer's) and checks that the frame material is among them. Stdlib
only. Exit 77: no data.

  python -I layer_uv_check.py <content folder holding world/ and dbfilesclient/>
"""
import glob
import os
import struct
import sys


def chunks(b, at=0, end=None):
    end = len(b) if end is None else end
    while at + 8 <= end:
        size = struct.unpack_from("<I", b, at + 4)[0]
        yield b[at:at + 4][::-1].decode("latin1"), at + 8, size
        at += 8 + size


def main():
    if len(sys.argv) < 2:
        print("no content folder given: skipped")
        return 77
    stg = sys.argv[1]
    folder = os.path.join(stg, "world", "wmo", "expansion10", "goblin")
    table_path = os.path.join(stg, "dbfilesclient", "texturefilepath.db2")
    if not (os.path.isdir(folder) and os.path.exists(table_path)):
        print("goblin folder or TextureFilePath.db2 missing: skipped")
        return 77
    table = open(table_path, "rb").read()
    rec, fld, size = struct.unpack_from("<III", table, 4)
    strings = 0x54 + fld * 4 + rec * size
    names = {}
    for r in range(rec):
        ident, off = struct.unpack_from("<II", table, 0x54 + fld * 4 + r * size)
        names[ident] = table[strings + off:table.index(bytes(1), strings + off)].decode("latin1").lower().replace(chr(92), "/").split("/")[-1]
    roots = {}

    def materials(root):
        if root not in roots:
            b = open(os.path.join(folder, root + ".wmo"), "rb").read()
            roots[root] = next(([struct.unpack_from("<16I", b, a + 64 * i) for i in range(s // 64)] for t, a, s in chunks(b) if t == "MOMT"), [])
        return roots[root]

    found = {}
    batches = 0
    for path in sorted(glob.glob(os.path.join(folder, "*_???.wmo"))):
        name = os.path.basename(path)[:-4]
        root = name[:-4]
        if "_lod" in name or not os.path.exists(os.path.join(folder, root + ".wmo")):
            continue
        b = open(path, "rb").read()
        d = {}
        for tag, at, csize in chunks(b):
            if tag == "MOGP":
                for t2, a2, s2 in chunks(b, at + 68, at + csize):
                    d.setdefault(t2, []).append((a2, s2))
        if "MOBA" not in d or len(d.get("MOTV", [])) < 4 or "MOC2" not in d or "MOVI" not in d:
            continue
        mats = materials(root)
        uv = [[struct.unpack_from("<2f", b, a + 8 * i) for i in range(s // 8)] for a, s in d["MOTV"][:4]]
        a, s = d["MOC2"][0]
        weights = [struct.unpack_from("<4B", b, a + 4 * i) for i in range(s // 4)]
        ai, si = d["MOVI"][0]
        idx = struct.unpack_from("<%dH" % (si // 2), b, ai)
        a, s = d["MOBA"][0]
        for i in range(s // 24):
            o = a + 24 * i
            start, count, _mn, _mx, flags, mat = struct.unpack_from("<IHHHBB", b, o + 12)
            if flags & 2:
                mat = struct.unpack_from("<H", b, o + 10)[0]
            if mat >= len(mats) or mats[mat][1] != 23:
                continue
            vs = sorted(set(v for v in idx[start:start + count] if v < len(weights) and v < len(uv[3])))
            if not vs:
                continue
            batches += 1
            spans = [max(max(u[v][0] for v in vs) - min(u[v][0] for v in vs), max(u[v][1] for v in vs) - min(u[v][1] for v in vs)) for u in uv]
            r = sum(weights[v][2] for v in vs) / len(vs) / 255
            g = sum(weights[v][1] for v in vs) / len(vs) / 255
            bl = sum(weights[v][0] for v in vs) / len(vs) / 255
            w = [r, g, bl, max(0.0, 1 - r - g - bl)]
            for k in (1, 2, 3):
                if spans[0] > 0.5 and spans[k] < 0.03 * spans[0] and w[k] > 0.1:
                    m = mats[mat]
                    textures = tuple(names.get(m[f], "?") for f in (6, 9, 10, 11))
                    found.setdefault(textures, []).append((name, i, k, round(spans[k], 4), round(w[k], 2)))
    print("%d four-layer batches read; layers with a near-constant coordinate (weight over 0.1):" % batches)
    for textures, items in sorted(found.items(), key=lambda kv: -len(kv[1]))[:8]:
        print("  %3d x layer %d of %s  e.g. %s" % (len(items), items[0][2], "/".join(t.replace(".blp", "") for t in textures), items[0][:2]))
    frame = [v for k, v in found.items() if "11go_goblin_metalpiece_01.blp" in k and "11go_goblin_sheetmetal_trim_01.blp" in k]
    ok = batches > 1000 and bool(frame) and sum(len(v) for v in frame) >= 4
    print("%-4s the shared frame material (metalpiece_01, metalpiece_02, sheetmetal_trim_01) has a near-constant layer coordinate" % ("ok" if ok else "FAIL"))
    return 0 if ok else 1


sys.exit(main())
