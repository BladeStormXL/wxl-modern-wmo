// SPDX-License-Identifier: GPL-3.0-or-later
// The native test's CMapObjGroup::QueryLighting beside Wow.exe's own, called by address on the same group: faces on
// each axis and on ties, points on and around each face, the root's header bit 0x2; then the cases where ours means
// to differ (no MOCV, MPY2 faces), checked against the expected result alone.
// Part of NativeStockTest.cpp: inside its anonymous namespace, after its helpers.

    using LightingFn = bool(__fastcall*)(CMapObjGroup*, void*, const C3Vector&, uint16_t, CImVector*, uint8_t*);

    /// A group of seven separate faces (three vertices each, 16-unit integer edges: every projected determinant is
    /// +-256) under a root of its own, built by hand: normals along z, x, y, x and y tied, all three tied, -z, -x and y
    /// tied. The face records are MOPY's unless `wide` is set.
    struct LightingGroup
    {
        static constexpr uint16_t kFaces = 7;
        C3Vector vertices[3 * kFaces];
        CImVector colors[3 * kFaces];
        uint16_t indices[3 * kFaces];
        Bytes records;                 ///< MOPY's records, or an MPY2 chunk (header then records)
        SMOHeader header;
        CMapObj root;
        CMapObjGroup group;

        void Make(bool wide)
        {
            const C3Vector corner[kFaces] = {{1, 2, 3}, {-3, 1, 2}, {2, -1, 4}, {0, 0, 0}, {1, 1, 1}, {5, 6, 7}, {-1, 2, -3}};
            const C3Vector e1[kFaces] = {{16, 0, 0}, {0, 16, 0}, {0, 0, 16}, {0, 0, 16}, {16, -16, 0}, {0, 16, 0}, {0, 0, 16}};
            const C3Vector e2[kFaces] = {{0, 16, 0}, {0, 0, 16}, {16, 0, 0}, {16, -16, 0}, {0, 16, -16}, {16, 0, 0}, {16, 16, 0}};
            for (uint16_t f = 0; f < kFaces; ++f)
            {
                const C3Vector& a = corner[f];
                vertices[3 * f] = a;
                vertices[3 * f + 1] = {a.x + e1[f].x, a.y + e1[f].y, a.z + e1[f].z};
                vertices[3 * f + 2] = {a.x + e2[f].x, a.y + e2[f].y, a.z + e2[f].z};
            }
            for (uint16_t v = 0; v < 3 * kFaces; ++v)
            {
                indices[v] = v;
                colors[v] = {static_cast<uint8_t>(v * 53 + 17), static_cast<uint8_t>(v * 101 + 5),
                             static_cast<uint8_t>(v * 37 + 200), static_cast<uint8_t>(v * 71 + 9)};
            }
            colors[0] = {200, 250, 255, 255};   // near 255: saturated once doubled
            std::memset(&header, 0, sizeof header);
            std::memset(&root, 0, sizeof root);
            root.m_header = &header;
            root.m_argbColor = {100, 50, 7, 99};
            std::memset(&group, 0, sizeof group);
            group.m_parent = &root;
            group.m_polyListSize = kFaces;
            group.m_vertexList = vertices;
            group.m_colorVertexList = colors;
            group.m_indices = indices;
            records.clear();
            if (wide)
            {
                // Flags u16 (0x20, 0x01 on odd faces, 0x100 on even ones), material u16 0xFFFF.
                Bytes mpy2(4 * kFaces);
                for (uint16_t f = 0; f < kFaces; ++f)
                {
                    const uint16_t face[2] = {static_cast<uint16_t>(0x20 | (f % 2 ? 0x01 : 0x100)), 0xFFFF};
                    std::memcpy(&mpy2[4 * f], face, 4);
                }
                Put(records, "MPY2", mpy2);
                group.m_filePtr = records.data();
                group.m_fileSize = static_cast<int32_t>(records.size());
                group.m_polyList = reinterpret_cast<SMOPoly*>(records.data() + 8);
            }
            else
            {
                const uint8_t flags[kFaces] = {0x21, 0x20, 0x01, 0x81, 0x04, 0x25, 0x00};
                for (uint16_t f = 0; f < kFaces; ++f)
                    records.push_back(flags[f]), records.push_back(static_cast<uint8_t>(f * 3));
                group.m_polyList = reinterpret_cast<SMOPoly*>(records.data());
            }
        }

        /// The point A + s (B - A) + t (C - A) of a face: weights s for B and t for C.
        C3Vector At(uint16_t f, float s, float t) const
        {
            const C3Vector& a = vertices[3 * f];
            const C3Vector& b = vertices[3 * f + 1];
            const C3Vector& c = vertices[3 * f + 2];
            return {a.x + s * (b.x - a.x) + t * (c.x - a.x), a.y + s * (b.y - a.y) + t * (c.y - a.y),
                    a.z + s * (b.z - a.z) + t * (c.z - a.z)};
        }

        /// Everything a call may read, for the check that it wrote none of it.
        Bytes Snapshot() const
        {
            Bytes out;
            auto add = [&](const void* p, size_t n) {
                out.insert(out.end(), static_cast<const uint8_t*>(p), static_cast<const uint8_t*>(p) + n);
            };
            add(vertices, sizeof vertices), add(colors, sizeof colors), add(indices, sizeof indices);
            add(records.data(), records.size()), add(&header, sizeof header), add(&root, sizeof root), add(&group, sizeof group);
            return out;
        }
    };

    struct Lit
    {
        bool result = false;
        CImVector color{0xCC, 0xCC, 0xCC, 0xCC};
        uint8_t flag = 0xCC;
        bool operator==(const Lit& o) const
        {
            return result == o.result && std::memcmp(&color, &o.color, 4) == 0 && flag == o.flag;
        }
    };

    Lit Light(LightingFn fn, LightingGroup& g, const C3Vector& point, uint16_t face)
    {
        Lit lit;
        lit.result = fn(&g.group, nullptr, point, face, &lit.color, &lit.flag);
        return lit;
    }

    void CleanroomLighting()
    {
        stock::Unstub(off::CMapObjGroup::QueryLighting_);
        const LightingFn client = reinterpret_cast<LightingFn>(off::CMapObjGroup::QueryLighting_);
        const LightingFn ours = &native::CMapObjGroup_QueryLighting;
        static LightingGroup g;
        g.Make(false);

        // Weights (s for B, t for C): vertices, edges, inside, the centroid (85.33 / 256: far from a truncation step),
        // then outside with B, C, A negative and two at once.
        const float third = 1.0f / 3.0f;
        const float st[][2] = {{0, 0},        {1, 0},     {0, 1},        {0.5f, 0},     {0, 0.5f},      {0.5f, 0.5f},
                               {0.25f, 0.75f}, {0.25f, 0.25f}, {0.125f, 0.625f}, {third, third}, {-0.25f, 0.5f}, {0.5f, -0.25f},
                               {0.75f, 0.5f}, {-0.25f, -0.25f}, {1.5f, -0.25f}, {-0.25f, 1.5f}, {-0.5f, -0.5f}, {2.5f, -1.75f}};
        bool same = true, unchanged = true;
        const uint16_t headerSets[] = {0x0, 0x2, 0xFFFD, 0xFFFF};   // none, 0x2 alone, all but 0x2, all
        for (uint16_t headerFlags : headerSets)
        {
            g.header.m_flags = headerFlags;
            for (uint16_t f = 0; f < LightingGroup::kFaces; ++f)
                for (const auto& w : st)
                {
                    C3Vector p = g.At(f, w[0], w[1]);
                    const Bytes before = g.Snapshot();
                    const Lit a = Light(ours, g, p, f);
                    const Lit b = Light(client, g, p, f);
                    same = same && a == b;
                    unchanged = unchanged && g.Snapshot() == before;
                }
            // Off the plane of the z face, by whole units along z: the projection drops it.
            const Lit a = Light(ours, g, {3.5f, 4.25f, 11}, 0), b = Light(client, g, {3.5f, 4.25f, 11}, 0);
            same = same && a == b;
            // Past the group's faces: the root's ambient colour, flag 0.
            for (uint16_t f : {LightingGroup::kFaces, uint16_t{0xFFFF}})
            {
                const Lit pa = Light(ours, g, {0, 0, 0}, f), pb = Light(client, g, {0, 0, 0}, f);
                same = same && pa == pb && pa.flag == 0 && std::memcmp(&pa.color, &g.root.m_argbColor, 4) == 0;
            }
        }
        Check(same, "QueryLighting over MOPY faces: Wow.exe's colour, flag and result on every axis and tie, every point, "
                    "with and without the root's bit 0x2, past the faces");
        Check(unchanged, "QueryLighting: nothing written but the colour and the flag");

        // A negative weight shared out (point outside the edge opposite B), a vertex's own colour, the face's flag 0x01.
        g.header.m_flags = 0x2;
        const bool outB = Light(ours, g, g.At(0, -0.25f, 0.5f), 0) == Light(client, g, g.At(0, -0.25f, 0.5f), 0);
        const bool onA = Light(ours, g, g.At(1, 0, 0), 1) == Light(client, g, g.At(1, 0, 0), 1);
        g.header.m_flags = 0;
        const bool onC = Light(ours, g, g.At(2, 0, 1), 2) == Light(client, g, g.At(2, 0, 1), 2);
        Check(outB && onA && onC, "QueryLighting: a negative weight shared out, a vertex's own colour, the face's flag 0x01");

        // No MOCV (ours alone): the root's ambient colour and flag 0, nothing else read (indices, vertices, faces and
        // the header nulled).
        g.group.m_colorVertexList = nullptr, g.group.m_indices = nullptr, g.group.m_vertexList = nullptr;
        g.group.m_polyList = nullptr, g.root.m_header = nullptr;
        const Lit none = Light(ours, g, {0, 0, 0}, 2);
        Check(none.result && none.flag == 0 && std::memcmp(&none.color, &g.root.m_argbColor, 4) == 0,
              "QueryLighting on a group without MOCV: the root's ambient colour, flag 0, nothing read");

        // MPY2 (ours alone): the colours of the same faces under MOPY, the flag from the u16's low byte at 4 bytes a face.
        static LightingGroup wide;
        wide.Make(true);
        g.Make(false);
        bool colors = true, flags = true;
        for (uint16_t headerFlags : {uint16_t{0x0}, uint16_t{0x2}})
        {
            g.header.m_flags = wide.header.m_flags = headerFlags;
            for (uint16_t f = 0; f < LightingGroup::kFaces; ++f)
                for (const auto& w : st)
                {
                    const Lit a = Light(ours, wide, wide.At(f, w[0], w[1]), f);
                    const Lit m = Light(ours, g, g.At(f, w[0], w[1]), f);
                    colors = colors && a.result && std::memcmp(&a.color, &m.color, 4) == 0;
                    flags = flags && a.flag == (f % 2 ? 1 : 0);
                }
        }
        Check(colors && flags, "QueryLighting over MPY2 faces: MOPY's colours, the flag read at 4 bytes a face");
    }
