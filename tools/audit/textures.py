# SPDX-License-Identifier: GPL-3.0-or-later
# The textures the root map objects of an exported folder name (MOMT texture_1/2/3 FileDataIDs): each must be named by
# TextureFilePath.db2 and the file must be in the folder.
#
#   python -I textures.py <exported folder> <TextureFilePath.db2> [strict]
#
# Also the inventory of the materials: by shader id its count, blend modes, flags and the slots it sets, and whether a draw path
# exists (the ids 0 to 23 do: the client's own shaders 0 to 6, and for 7 to 23 the stock family each is mapped to).
# Unresolved textures are listed; with `strict` they fail the run (an export defect, not ours).
import collections
import os
import re
import struct
import sys

BS = chr(92)
stg, table = sys.argv[1], sys.argv[2]
strict = len(sys.argv) > 3 and sys.argv[3] == 'strict'
KNOWN = set(range(24))
inv = collections.defaultdict(lambda: [0, collections.Counter(), collections.Counter(), collections.Counter()])


def load(p):
    d = open(p, 'rb').read()
    rc, fc, rs, ss = struct.unpack('<4I', d[4:20])
    rec0 = 84 + 8               # WDC1: the header and two field descriptions, then the records
    st = rec0 + rc * rs
    out = {}
    for i in range(rc):
        a, b = struct.unpack('<II', d[rec0 + i * 8:rec0 + i * 8 + 8])
        pos = (rec0 + i * 8 + 4) + b - st if False else b
        out[a] = d[st + pos: d.index(b'\0', st + pos)].decode('latin1') if 0 <= pos < ss else None
    return out


t = load(table)
users = collections.defaultdict(set)
slotuse, slotmiss, badmat = collections.Counter(), collections.Counter(), set()
for dp, _, fs in os.walk(os.path.join(stg, 'world')):
    for f in fs:
        if not f.endswith('.wmo') or re.search(r'_\d{3}(_lod\d)?\.wmo$', f):
            continue
        d = open(os.path.join(dp, f), 'rb').read()
        if d[12:16][::-1] != b'MOHD':
            continue
        o = 12
        while o + 8 <= len(d):
            tg = d[o:o + 4][::-1]
            s = struct.unpack('<I', d[o + 4:o + 8])[0]
            if tg == b'MOMT':
                for i in range(s // 64):
                    e = struct.unpack('<16I', d[o + 8 + i * 64:o + 8 + i * 64 + 64])
                    row = inv[e[1]]
                    row[0] += 1
                    row[1][e[2]] += 1
                    row[2][e[0] & 0xFF] += 1
                    row[3][''.join(str(n + 1) if e[c] else '-' for n, c in enumerate((3, 6, 9)))] += 1
                    # texture_1/2/3, then the six words shader 22 and 23 keep more FileDataIDs in
                    slots = (3, 6, 9) + ((10, 11, 12, 13, 14, 15) if e[1] in (22, 23) else ())
                    for c in slots:
                        if e[c]:
                            users[e[c]].add((f, i, e[1]))
                            slotuse[(e[1], c)] += 1
                            if not t.get(e[c]):
                                slotmiss[(e[1], c)] += 1
                                badmat.add((f, i, e[1]))
            o += 8 + s
unnamed = sorted(i for i in users if not t.get(i))
missing = sorted((i, t[i]) for i in users if t.get(i) and not os.path.exists(os.path.join(stg, t[i].replace(BS, '/'))))
print('texture ids named by the roots:', len(users))
print('not named by TextureFilePath:', len(unnamed))
for i in unnamed[:20]:
    print('  ', i, sorted(users[i])[:2])
print('named, file not in the folder:', len(missing))
for i, p in missing[:20]:
    print('  ', i, p, sorted(users[i])[:2])
print('materials with an unresolved texture:', len(badmat), 'by shader', dict(collections.Counter(k[2] for k in badmat)))
for k in sorted(slotuse):
    if slotmiss[k]:
        print('  shader %d word %d: %d set, %d unnamed' % (k[0], k[1], slotuse[k], slotmiss[k]))
print('shader id: materials, blend modes, flags, texture_1/2/3 set')
for k in sorted(inv):
    n, bl, fl, sl = inv[k]
    print('  %2d: %5d  blend %s  flags %s  slots %s%s' % (k, n, dict(bl), dict(fl.most_common(3)), dict(sl), '' if k in KNOWN else '  NO DRAW PATH'))
nopath = sorted(k for k in inv if k not in KNOWN)
print('shader ids with no draw path:', nopath)
sys.exit(1 if nopath or (strict and (unnamed or missing)) else 0)
