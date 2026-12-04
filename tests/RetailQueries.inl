// SPDX-License-Identifier: GPL-3.0-or-later
// The retail corpus test's checks of a group: Wow.exe's rays, MPY2 faces and ground types, liquids.
// Part of RetailCorpus.cpp: inside its anonymous namespace, after its helpers.

    /// Wow.exe's CMapObj::Intersect inside a query scope of the group (its faces' size), guarded: false when it faults.
    bool Intersect(CMapObj* root, uint32_t group, C3Vector start, C3Vector end, bool& hit)
    {
        polyq::Hit h;
        if (!polyq::Ray(root, group, start, end, h))
            return false;
        hit = h.hit;
        return true;
    }

    /// What Wow.exe's queries find over a group with MPY2 faces (through the native face readers), checked against
    /// its file: a ray through the middle of each sampled face of its BSP finds it or a nearer face, on the plane of
    /// the face it gives; a box around the group finds every face of its BSP; GetGroundType gives MOQG's value or the
    /// face's material's.
    struct WideTotals
    {
        uint64_t groups = 0, faceRays = 0, faceMisses = 0, faceRaysCapped = 0, boxGroups = 0, boxMismatch = 0, boxOverflow = 0,
                 groundTypes = 0, groundMismatch = 0, queryGround = 0;
        std::string firstMiss;
    };
    WideTotals g_wide;

    /// What Wow.exe makes of a group's liquid, against its file: its type as MOGP and MOHD say; Wow.exe's own index
    /// strip (CMapObj::BuildLiquidIndices) draws exactly the tiles with liquid (never a no-liquid 0x?F tile, nor a
    /// shared 0x80 one); Wow.exe's own QueryLiquid finds the liquid at the middle of each tile with liquid at the
    /// file's height, and none over a tile without; the heights the strip draws, against the group's box.
    struct LiquidTotals
    {
        uint64_t groups = 0, typeMismatch = 0, tiles = 0, drawnTiles = 0, undrawnTiles = 0, strayTriangles = 0,
                 missingTiles = 0, queries = 0, queryMismatch = 0, heightsOutside = 0, heightsFar = 0;
        std::string firstMismatch;
    };
    LiquidTotals g_liquid;

    void* __fastcall StubLiquidTypeRecord(void*, void*, int32_t)
    {
        static uint8_t row[512] = {};   // a type's row: no flag (no surface offset)
        return row;
    }

    int32_t ExpectedLiquidType(const CMapObj& root, const CMapObjGroup& g, uint32_t groupLiquid)
    {
        const bool dbc = root.m_header && (root.m_header->m_flags & 0x4);
        uint32_t v = dbc ? groupLiquid : (groupLiquid == 15 ? 0 : groupLiquid + 1);
        if (v && v < 21)
        {
            switch ((v - 1) & 3)
            {
            case 0: return (g.m_flags & 0x80000) ? 14 : 13;
            case 1: return 14;
            case 2: return 19;
            case 3: return 20;
            }
        }
        return static_cast<int32_t>(v);
    }

    void CheckLiquid(CMapObj& root, uint32_t index, const std::string& name)
    {
        CMapObjGroup& g = *root.m_mapObjGroupArray[index];
        if (!g.m_liquidType || !g.m_liquidTiles.x || !g.m_liquidTiles.y || !g.m_liquidTileList)
            return;
        ++g_liquid.groups;
        uint8_t* begin;
        uint8_t* end;
        uint32_t groupLiquid = 0;
        if (bind::MogpData(static_cast<uint8_t*>(g.m_filePtr), static_cast<uint32_t>(g.m_fileSize), begin, end))
            std::memcpy(&groupLiquid, begin - 0x44 + 0x34, 4);
        // A type an older root leaves to its tiles (MOGP 15 without MOHD 0x4: FindLiquidType) is not MOGP's: only a
        // type MOGP gives is held to it.
        const bool byTiles = !(root.m_header && (root.m_header->m_flags & 0x4)) && groupLiquid == 15;
        if (groupLiquid && !byTiles && g.m_liquidType != ExpectedLiquidType(root, g, groupLiquid) && g_liquid.typeMismatch++ == 0)
            g_liquid.firstMismatch = name;
        const int32_t xt = g.m_liquidTiles.x, yt = g.m_liquidTiles.y, xv = g.m_liquidVerts.x;
        auto visible = [&](int32_t x, int32_t y) {
            const uint8_t f = reinterpret_cast<const uint8_t*>(g.m_liquidTileList)[y * xt + x];
            return (f & 0xF) != 0xF && !(f & 0x80);
        };
        auto height = [&](int32_t v) { float h; std::memcpy(&h, reinterpret_cast<const uint8_t*>(g.m_liquidVertexList) + 8 * v + 4, 4); return h; };
        // Wow.exe's strip over the tiles, no shared column or row.
        static TSGrowableArray_unsignedchar shared[2];
        std::memset(shared, 0, sizeof shared);
        std::vector<uint16_t> strip(static_cast<size_t>(xt) * yt * 4 + static_cast<size_t>(yt) * 8 + 16);
        uint16_t* cursor = strip.data();
        using Build = void(__fastcall*)(CMapObj*, void*, CMapObjGroup*, const TSGrowableArray_unsignedchar*, uint16_t**, uint16_t);
        reinterpret_cast<Build>(off::CMapObj::BuildLiquidIndices)(&root, nullptr, &g, shared, &cursor, 0);
        std::vector<uint8_t> covered(static_cast<size_t>(xt) * yt, 0);
        const size_t n = static_cast<size_t>(cursor - strip.data());
        const float lo = g.m_bbox.b.z, hi = g.m_bbox.t.z;
        for (size_t i = 0; i + 2 < n; ++i)
        {
            const uint16_t a = strip[i], b = strip[i + 1], c = strip[i + 2];
            if (a == b || b == c || a == c)
                continue;
            const int32_t tx = std::min({a % xv, b % xv, c % xv}), ty = std::min({a / xv, b / xv, c / xv});
            if (tx >= xt || ty >= yt || !visible(tx, ty))
            {
                ++g_liquid.strayTriangles;
                continue;
            }
            covered[static_cast<size_t>(ty) * xt + tx] = 1;
            for (uint16_t v : {a, b, c})
            {
                const float h = height(v);
                if (!(h >= lo - 1 && h <= hi + 1))
                    ++g_liquid.heightsOutside, g_liquid.heightsFar += !(h >= lo - 10 && h <= hi + 10);
            }
        }
        // Wow.exe's QueryLiquid at the middle of every tile, just under its surface.
        using Query = bool(__fastcall*)(CMapObjGroup*, void*, const C3Vector&, int32_t*, float*);
        for (int32_t y = 0; y < yt; ++y)
            for (int32_t x = 0; x < xt; ++x)
            {
                ++g_liquid.tiles;
                const bool shown = visible(x, y);
                g_liquid.drawnTiles += shown, g_liquid.undrawnTiles += !shown;
                if (shown && !covered[static_cast<size_t>(y) * xt + x])
                    ++g_liquid.missingTiles;
                const int32_t v0 = y * xv + x, v1 = v0 + xv;
                const float want = ((height(v0) + height(v0 + 1)) * 0.5f + (height(v1) + height(v1 + 1)) * 0.5f) * 0.5f;
                const C3Vector at{g.m_liquidCorner.x + (x + 0.5f) * 4.1666665f, g.m_liquidCorner.y + (y + 0.5f) * 4.1666665f,
                                  want - 0.5f};
                int32_t type = 0;
                float level = 0;
                ++g_liquid.queries;
                const bool found = reinterpret_cast<Query>(off::CMapObjGroup::QueryLiquid)(&g, nullptr, at, &type, &level);
                const bool noLiquid = (reinterpret_cast<const uint8_t*>(g.m_liquidTileList)[y * xt + x] & 0xF) == 0xF;
                const bool right = noLiquid ? !found
                                            : found && type == g.m_liquidType && std::fabs(level - want) <= 1e-3f * (1 + std::fabs(want));
                g_liquid.queryMismatch += !right;
            }
    }

    void CheckWide(CMapObj& root, uint32_t index, const std::string& name)
    {
        CMapObjGroup& g = *root.m_mapObjGroupArray[index];
        uint8_t* begin;
        uint8_t* end;
        if (!bind::MogpData(static_cast<uint8_t*>(g.m_filePtr), static_cast<uint32_t>(g.m_fileSize), begin, end))
            return;
        bind::GroupChunks c;
        bind::IndexGroup(begin, end, c);
        ++g_wide.groups;
        polyq::UseDigestCache(true);
        // The faces the BSP holds.
        std::vector<uint16_t> bsp(reinterpret_cast<const uint16_t*>(c.mobr.data),
                                  reinterpret_cast<const uint16_t*>(c.mobr.data) + c.mobr.size / 2);
        std::sort(bsp.begin(), bsp.end());
        bsp.erase(std::unique(bsp.begin(), bsp.end()), bsp.end());
        bsp.erase(std::remove_if(bsp.begin(), bsp.end(), [&](uint16_t f) { return f >= g.m_polyListSize; }), bsp.end());
        // The faces of a leaf past Wow.exe's 8,192 per query (BspQuery::testFaces): the client's query stops before
        // them, ours (LargeLeaves) tests them.
        std::vector<uint8_t> capped(static_cast<size_t>(g.m_polyListSize), 0);
        for (uint32_t n = 0; c.mobn && n < c.mobn.size / 16; ++n)
        {
            const uint8_t* node = c.mobn.data + 16 * n;
            uint16_t flags, count;
            uint32_t start;
            std::memcpy(&flags, node, 2), std::memcpy(&count, node + 6, 2), std::memcpy(&start, node + 8, 4);
            if (!(flags & 4) || count < 0x2000)
                continue;
            for (uint32_t k = 0; k < count && 2 * (start + k) + 2 <= c.mobr.size; ++k)
            {
                uint16_t face;
                std::memcpy(&face, c.mobr.data + 2 * (start + k), 2);
                if (face < capped.size())
                    capped[face] = 1;
            }
        }
        const size_t step = bsp.size() > 64 ? bsp.size() / 64 : 1;
        for (size_t k = 0; k < bsp.size(); k += step)
        {
            if (capped[bsp[k]])
            {
                ++g_wide.faceRaysCapped;
                if (!native::g_switches.largeLeaves)
                    continue;
            }
            const uint16_t* v = &g.m_indices[3 * bsp[k]];
            const C3Vector a = g.m_vertexList[v[0]], b = g.m_vertexList[v[1]], d = g.m_vertexList[v[2]];
            const C3Vector e1{b.x - a.x, b.y - a.y, b.z - a.z}, e2{d.x - a.x, d.y - a.y, d.z - a.z};
            C3Vector n{e1.y * e2.z - e1.z * e2.y, e1.z * e2.x - e1.x * e2.z, e1.x * e2.y - e1.y * e2.x};
            const float len = std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
            if (len < 1e-3f)
                continue;   // a sliver: no middle to aim at
            n = {n.x / len, n.y / len, n.z / len};
            const C3Vector mid{(a.x + b.x + d.x) / 3, (a.y + b.y + d.y) / 3, (a.z + b.z + d.z) / 3};
            polyq::Hit hit;
            ++g_wide.faceRays;
            // A segment through the middle of the face: the query finds it, or a face nearer on the way (a coplanar
            // layer, a hull); the face it gives lies where the hit is, by the file's own vertices.
            constexpr float kReach = 0.5f;
            const C3Vector from{mid.x + n.x * kReach, mid.y + n.y * kReach, mid.z + n.z * kReach};
            const C3Vector to{mid.x - n.x * kReach, mid.y - n.y * kReach, mid.z - n.z * kReach};
            const bool ran = polyq::Ray(&root, index, from, to, hit);
            bool onFace = false;
            if (ran && hit.hit && hit.face >= 0 && hit.face < g.m_polyListSize && hit.t <= 0.51f)
            {
                const C3Vector at{from.x + (to.x - from.x) * hit.t, from.y + (to.y - from.y) * hit.t, from.z + (to.z - from.z) * hit.t};
                const uint16_t* w = &g.m_indices[3 * hit.face];
                const C3Vector p0 = g.m_vertexList[w[0]], p1 = g.m_vertexList[w[1]], p2 = g.m_vertexList[w[2]];
                const C3Vector f1{p1.x - p0.x, p1.y - p0.y, p1.z - p0.z}, f2{p2.x - p0.x, p2.y - p0.y, p2.z - p0.z};
                C3Vector m{f1.y * f2.z - f1.z * f2.y, f1.z * f2.x - f1.x * f2.z, f1.x * f2.y - f1.y * f2.x};
                const float ml = std::sqrt(m.x * m.x + m.y * m.y + m.z * m.z);
                onFace = ml > 0 && std::fabs((at.x - p0.x) * m.x + (at.y - p0.y) * m.y + (at.z - p0.z) * m.z) / ml < 0.01f;
            }
            if (!onFace)
            {
                if (g_wide.faceMisses < 8)
                    std::printf("  miss %s face %u: hit %d t %g face %d\n", name.c_str(), bsp[k], hit.hit, hit.t, hit.face);
                if (g_wide.faceMisses++ == 0)
                    g_wide.firstMiss = name;
            }
        }
        // A box around the group: every face of the BSP (as many hits as the collision pools hold: 16,384 with
        // LargeLeaves, the client's 8,192 without).
        if (bsp.size() < (native::g_switches.largeLeaves ? 0x4000u : 0x2000u))
        {
            const CAaBox around{{g.m_bbox.b.x - 1, g.m_bbox.b.y - 1, g.m_bbox.b.z - 1}, {g.m_bbox.t.x + 1, g.m_bbox.t.y + 1, g.m_bbox.t.z + 1}};
            std::vector<uint16_t> found;
            ++g_wide.boxGroups;
            if (!polyq::BoxTris(&g, around, found) || found != bsp)
                ++g_wide.boxMismatch;
        }
        else
            ++g_wide.boxOverflow;
        // Ground types: MOQG's where the face carries 0x100, else its material's.
        static CMapObjDef def;
        std::memset(&def, 0, sizeof def);
        def.m_owner = &root;
        uint32_t first = 0;
        if (c.mogx && c.mogx.size >= 4)
            std::memcpy(&first, c.mogx.data, 4);
        for (uint32_t f = 0; f < static_cast<uint32_t>(g.m_polyListSize); ++f)
        {
            const uint8_t* p = c.mpy2.data + 4 * f;
            const uint32_t flags = p[0] | p[1] << 8, material = p[2] | p[3] << 8;
            int32_t want;
            if ((flags & 0x100) && c.moqg && f >= first && f - first < c.moqg.size / 4)
                std::memcpy(&want, c.moqg.data + 4 * (f - first), 4), ++g_wide.queryGround;
            else
                want = material < static_cast<uint32_t>(root.m_materialsCount)
                           ? static_cast<int32_t>(root.m_materialList[material].m_groundType) : -1;
            ++g_wide.groundTypes;
            g_wide.groundMismatch += native::CMapObjDef_GetGroundType(&def, nullptr, index, static_cast<uint16_t>(f)) != want;
        }
        polyq::UseDigestCache(false);
    }
