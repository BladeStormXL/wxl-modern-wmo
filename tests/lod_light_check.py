# SPDX-License-Identifier: GPL-3.0-or-later
"""A level group lit like the base groups it replaces.

For exported Terremine roots (a content folder: world/wmo/expansion10/goblin), compares the mean colour of the base
groups (their batches' albedo textures times the scene's light plus the group's vertex colours, as the client's unified
path and programs/MapObjVertex.hlsl light them) with the mean colour of their level 1 group (programs/MapObjPixel.hlsl,
form 21: the colour texture and the `_l` texture with LOD_ALBEDO and LOD_BAKE of MapObjCommon.hlsl), for the same scene
light. The weighted mean must agree within 5 %, each named building within 35 % (the arena seating, whose baked vertex colours
are the brightest, is the worst: +30 %). Stdlib only; needs the blp decoder: the folder holding it comes from the environment
variable WXL_BLP_TOOL, which has no default. When it is unset (or is not a folder) the script says so on stderr and exits with
2. Exit 77: no data.

  python -I lod_light_check.py <content folder holding world/ and dbfilesclient/> <programs folder> [roots to read]
"""
import glob
import os
import re
import struct
import sys

LIMIT = int(sys.argv[3]) if len(sys.argv) > 3 else 400
NAMED = ("11go_goblin_building_01", "11go_goblin_building_02", "11go_goblin_arena_seating_01", "11go_goblin_bilgewater_headquarters")
LIGHTS = (0.5, 0.8, 1.0)   # the scene's light after the client's 0.5 diffuse: sun x N.L + ambient, saturated


def main():
    if len(sys.argv) < 3 or not os.path.isdir(sys.argv[1]):
        print("no content folder given: skipped")
        return 77
    staging, programs = sys.argv[1], sys.argv[2]
    tool = os.environ.get("WXL_BLP_TOOL")
    if not tool or not os.path.isdir(tool):
        print("WXL_BLP_TOOL must name the folder of the blp decoder (it is unset or not a folder)", file=sys.stderr)
        return 2
    table_path = os.path.join(staging, "dbfilesclient", "texturefilepath.db2")
    folder = os.path.join(staging, "world", "wmo", "expansion10", "goblin")
    if not (os.path.exists(table_path) and os.path.isdir(folder)):
        print("TextureFilePath.db2 or the goblin folder missing: skipped")
        return 77
    sys.path.insert(0, tool)
    sys.path.insert(0, os.path.join(os.path.dirname(tool), "png"))
    import blp

    common = open(os.path.join(programs, "MapObjCommon.hlsl"), encoding="utf-8").read()
    albedo = float(re.search(r"#define LOD_ALBEDO\s+([0-9.]+)", common).group(1))
    bake = float(re.search(r"#define LOD_BAKE\s+([0-9.]+)", common).group(1))

    table = open(table_path, "rb").read()
    records, fields, size = struct.unpack_from("<III", table, 4)
    strings = 0x54 + fields * 4 + records * size
    paths = {}
    for r in range(records):
        at = 0x54 + fields * 4 + r * size
        ident, off = struct.unpack_from("<II", table, at)
        end = table.index(bytes(1), strings + off)
        paths[ident] = table[strings + off:end].decode("latin1").replace(chr(92), "/")

    cache = {}

    def mean(path):
        if path not in cache:
            tex = blp.open_blp(path)
            try:
                img = tex.decode(mip=5)
            except Exception:
                img = tex.decode(mip=3)
            n = img.width * img.height
            px = img.pixels
            cache[path] = [sum(px[k::4]) / n / 255.0 for k in range(3)]
        return cache[path]

    def lum(c):
        return 0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2]

    def chunks(b, at=0, end=None):
        end = len(b) if end is None else end
        while at + 8 <= end:
            csize = struct.unpack_from("<I", b, at + 4)[0]
            yield b[at:at + 4][::-1].decode("latin1"), at + 8, csize
            at += 8 + csize

    def materials(path):
        b = open(path, "rb").read()
        for tag, at, csize in chunks(b):
            if tag == "MOMT":
                return [struct.unpack_from("<12I", b, at + 64 * i) for i in range(csize // 64)]
        return []

    def group(path):
        b = open(path, "rb").read()
        out = {}
        for tag, at, csize in chunks(b):
            if tag == "MOGP":
                for t2, a2, s2 in chunks(b, at + 68, at + csize):
                    out.setdefault(t2, (b, a2, s2))
        return out

    roots = sorted(set(re.sub(r"_\d{3}_lod1\.wmo$", "", os.path.basename(p)) for p in glob.glob(os.path.join(folder, "*_lod1.wmo"))))
    rows, named = [], {}
    for root in roots[:LIMIT]:
        root_path = os.path.join(folder, root + ".wmo")
        if not os.path.exists(root_path):
            continue
        mats = materials(root_path)
        for lod in sorted(glob.glob(os.path.join(folder, root + "_???_lod1.wmo"))):
            index = lod[-12:-9]
            base = os.path.join(folder, "%s_%s.wmo" % (root, index))
            colour, light = (os.path.join(folder, "%s_%s_lod1%s.blp" % (root, index, s)) for s in ("", "_l"))
            if not (os.path.exists(base) and os.path.exists(colour) and os.path.exists(light)):
                continue
            g = group(base)
            if "MOCV" not in g or "MOBA" not in g or "MOVI" not in g:
                continue
            cb, ca, cs = g["MOCV"]
            verts = cs // 4
            vertex = [struct.unpack_from("<4B", cb, ca + 4 * i) for i in range(verts)]
            bb, ab, sb = g["MOBA"]
            bi, ai, si = g["MOVI"]
            idx = struct.unpack_from("<%dH" % (si // 2), bi, ai)
            weight = alb = col = 0.0
            for i in range(sb // 24):
                o = ab + 24 * i
                start, count, _mn, _mx, flags, mat = struct.unpack_from("<IHHHBB", bb, o + 12)
                if flags & 2:
                    mat = struct.unpack_from("<H", bb, o + 10)[0]
                if mat >= len(mats) or mats[mat][2] != 0 or mats[mat][3] not in paths:
                    continue   # blended batches (glass) are not part of the level's colour
                texture = os.path.join(staging, paths[mats[mat][3]])
                used = [v for v in idx[start:start + count] if v < verts]
                if not used or not os.path.exists(texture):
                    continue
                c = lum([sum(vertex[v][k] for v in used) / len(used) / 255.0 for k in (2, 1, 0)])
                weight += count
                alb += count * lum(mean(texture))
                col += count * c
            if not weight:
                continue
            row = (weight, alb / weight, col / weight, lum(mean(colour)), lum(mean(light)))
            rows.append(row)
            if root in NAMED:
                named.setdefault(root, []).append(row)
    if not rows:
        print("no level group read: skipped")
        return 77

    failures = checks = 0

    def check(ok, what):
        nonlocal failures, checks
        checks += 1
        failures += not ok
        print("%-4s %s" % ("ok" if ok else "FAIL", what))

    def ratio(rs, light):
        base = sum(r[0] * r[1] * (light + 2 * r[2]) for r in rs)
        level = sum(r[0] * albedo * r[3] * (light + 2 * bake * r[4]) for r in rs)
        return level / base

    check(len(rows) >= 30, "%d level 1 groups read" % len(rows))
    for light in LIGHTS:
        r = ratio(rows, light)
        check(abs(r - 1) <= 0.05, "light %.1f: level 1 / base mean colour over %d groups = %.3f (within 5 %%)" % (light, len(rows), r))
    for root in NAMED:
        if root in named:
            for light in LIGHTS:
                r = ratio(named[root], light)
                check(abs(r - 1) <= 0.35, "light %.1f: %s level 1 / base = %.3f (within 35 %%)" % (light, root, r))
    print("lod-light: %d checks, %d failures" % (checks, failures))
    return 1 if failures else 0


sys.exit(main())
