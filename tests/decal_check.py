# SPDX-License-Identifier: GPL-3.0-or-later
"""The z-fighting decals of Undermine's warehouse floor are the blended batches the decal depth bias covers.

Reads 11go_goblin_warehouse_02 (its root and group files of the exported folder) and finds the horizontal triangles of one
batch lying on those of another within 3 mm (a decal over a floor: the client's 24-bit depth cannot tell them apart at a
distance). Checks that such pairs with a blended or alpha-keyed batch (blend mode other than 0: the batches DecalBias gives the
depth bias) exist; the pairs between two opaque materials are counted (information, not covered). Stdlib only. Exit 77: no data.

  python -I decal_check.py <content folder holding world/>
"""
import collections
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
    folder = os.path.join(sys.argv[1], "world", "wmo", "expansion10", "goblin")
    root_path = os.path.join(folder, "11go_goblin_warehouse_02.wmo")
    if not os.path.exists(root_path):
        print("warehouse_02 not in the folder: skipped")
        return 77
    root = open(root_path, "rb").read()
    mats = []
    for tag, at, size in chunks(root):
        if tag == "MOMT":
            mats = [struct.unpack_from("<12I", root, at + 64 * i) for i in range(size // 64)]
    covered = uncovered = opaque_pairs = 0
    for index in range(3):
        path = os.path.join(folder, "11go_goblin_warehouse_02_%03d.wmo" % index)
        if not os.path.exists(path):
            continue
        b = open(path, "rb").read()
        d = {}
        for tag, at, size in chunks(b):
            if tag == "MOGP":
                for t2, a2, s2 in chunks(b, at + 68, at + size):
                    d.setdefault(t2, (a2, s2))
        if "MOVT" not in d or "MOVI" not in d or "MOBA" not in d:
            continue
        a, s = d["MOVT"]
        verts = [struct.unpack_from("<3f", b, a + 12 * i) for i in range(s // 12)]
        a, s = d["MOVI"]
        idx = struct.unpack_from("<%dH" % (s // 2), b, a)
        a, s = d["MOBA"]
        tris = []   # (batch material, points, normal z)
        for i in range(s // 24):
            o = a + 24 * i
            start, count, _mn, _mx, flags, mat = struct.unpack_from("<IHHHBB", b, o + 12)
            if flags & 2:
                mat = struct.unpack_from("<H", b, o + 10)[0]
            for t in range(0, count, 3):
                p = [verts[v] for v in idx[start + t:start + t + 3]]
                nx = (p[1][1] - p[0][1]) * (p[2][2] - p[0][2]) - (p[1][2] - p[0][2]) * (p[2][1] - p[0][1])
                ny = (p[1][2] - p[0][2]) * (p[2][0] - p[0][0]) - (p[1][0] - p[0][0]) * (p[2][2] - p[0][2])
                nz = (p[1][0] - p[0][0]) * (p[2][1] - p[0][1]) - (p[1][1] - p[0][1]) * (p[2][0] - p[0][0])
                n = (nx * nx + ny * ny + nz * nz) ** 0.5
                if n > 1e-9 and abs(nz / n) > 0.9:
                    tris.append((i, mat, p, (nx / n, ny / n, nz / n)))
        grid = collections.defaultdict(list)
        for k, (_bi, _m, p, _n) in enumerate(tris):
            grid[(int(sum(q[0] for q in p) / 3 // 2), int(sum(q[1] for q in p) / 3 // 2))].append(k)

        def inside(pt, p):
            def side(u, v, w):
                return (u[0] - w[0]) * (v[1] - w[1]) - (v[0] - w[0]) * (u[1] - w[1])
            s1, s2, s3 = side(pt, p[0], p[1]), side(pt, p[1], p[2]), side(pt, p[2], p[0])
            return not ((s1 < 0 or s2 < 0 or s3 < 0) and (s1 > 0 or s2 > 0 or s3 > 0))

        seen = set()
        for bi, mat, p, n in tris:
            cen = [sum(q[k] for q in p) / 3 for k in range(3)]
            for dx in (-1, 0, 1):
                for dy in (-1, 0, 1):
                    for j in grid.get((int(cen[0] // 2) + dx, int(cen[1] // 2) + dy), []):
                        bj, mj, pj, nj = tris[j]
                        if bj == bi or not inside(cen, pj):
                            continue
                        zj = pj[0][2] - (nj[0] * (cen[0] - pj[0][0]) + nj[1] * (cen[1] - pj[0][1])) / nj[2]
                        dz = cen[2] - zj
                        if abs(dz) >= 0.003 or dz < 0:
                            continue   # each pair once: from the upper triangle
                        key = (index, bi, bj, round(cen[0], 1), round(cen[1], 1))
                        if key in seen:
                            continue
                        seen.add(key)
                        if mats[mat][2] != 0 or mats[mj][2] != 0:
                            covered += 1   # one of the two is blended: it is drawn nearer by the bias, over or under the other
                        else:
                            opaque_pairs += 1
    print("surfaces laid over another within 3 mm: %d with a blended batch (covered by the depth bias), %d between two opaque "
          "materials (not covered)" % (covered, opaque_pairs))
    ok = covered >= 2
    print("%-4s warehouse_02: blended decals coplanar with a floor batch found" % ("ok" if ok else "FAIL"))
    return 0 if ok else 1


sys.exit(main())
