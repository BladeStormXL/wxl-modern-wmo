// SPDX-License-Identifier: GPL-3.0-or-later
// The native test's CAaBspDigestCache::GenerateDigest beside Wow.exe's own, called by address on the same leaves: the
// client box group's leaf under every flag set, leaves built by hand (empty, 300 and 301 faces, 9,800 faces, more
// than 450 vertices, a face repeated); then MPY2 faces, where ours means to differ, checked against the expected result.
// Part of NativeStockTest.cpp: inside its anonymous namespace, after CleanroomSegmentTest.inl (LinkFlagSets).

    using DigestFn = void(__fastcall*)(CAaBspDigestCache*, void*, CAaBspNodeDigest*, const CAaBsp&, const CAaBspNode*, SMOPoly*,
                                       const C3Vector*, const uint16_t*);

    /// One BSP leaf and the group arrays it names: vertices, face records, three vertex numbers a face, and the BSP's
    /// face list (the leaf's faces after `lead` others).
    struct DigestLeaf
    {
        std::vector<C3Vector> vertices;
        std::vector<uint16_t> indices;
        Bytes faces;                   ///< `size` bytes a face
        std::vector<uint16_t> list;
        CAaBsp bsp{};
        CAaBspNode node{};

        /// The leaf over `faces` of the list, after its first `lead` entries.
        void Bind(uint32_t lead, uint32_t count)
        {
            bsp.m_nodeFaceIndices = list.data();
            bsp.m_nNodeFaceIndices = static_cast<uint32_t>(list.size());
            node.m_flags = 4;   // a leaf
            node.m_negChild = node.m_posChild = 0xFFFF;
            node.m_faceStart = lead;
            node.m_nFaces = static_cast<uint16_t>(count);
        }
    };

    /// Varied MOPY records for `count` faces: flags with and without the visited mark, material bytes.
    Bytes DigestRecords(uint32_t count)
    {
        Bytes faces(2u * count);
        for (uint32_t f = 0; f < count; ++f)
            faces[2 * f] = static_cast<uint8_t>((f * 13 + 1) | (f % 3 ? 0x00 : 0x80)), faces[2 * f + 1] = static_cast<uint8_t>(f * 7);
        return faces;
    }

    /// A leaf of `count` faces over a grid `width` cells wide (two faces a cell, the vertices shared as MakeGrid's),
    /// the list holding three other faces before the leaf's.
    DigestLeaf GridLeaf(uint32_t count, uint32_t width)
    {
        DigestLeaf leaf;
        const uint32_t cells = (count + 1) / 2, rows = (cells + width - 1) / width, n = width + 1;
        for (uint32_t y = 0; y <= rows; ++y)
            for (uint32_t x = 0; x <= width; ++x)
                leaf.vertices.push_back({static_cast<float>(x), static_cast<float>(y), static_cast<float>((x * y) % 5)});
        for (uint32_t c = 0; c < cells; ++c)
        {
            const uint16_t a = static_cast<uint16_t>((c / width) * n + c % width), b = static_cast<uint16_t>(a + 1),
                           d = static_cast<uint16_t>(a + n), e = static_cast<uint16_t>(d + 1);
            leaf.indices.insert(leaf.indices.end(), {a, b, e, a, e, d});
        }
        leaf.indices.resize(3u * count);
        leaf.faces = DigestRecords(count);
        leaf.list = {0, 0, 0};
        for (uint32_t f = 0; f < count; ++f)
            leaf.list.push_back(static_cast<uint16_t>(f));
        leaf.Bind(3, count);
        return leaf;
    }

    /// A leaf of `count` faces that share vertex 0 alone: face f names vertices 0, 2f + 1 and 2f + 2.
    DigestLeaf FanLeaf(uint32_t count)
    {
        DigestLeaf leaf;
        for (uint32_t v = 0; v < 2 * count + 1; ++v)
            leaf.vertices.push_back({static_cast<float>(v), -static_cast<float>(v) / 4, 1.5f});
        for (uint32_t f = 0; f < count; ++f)
            leaf.indices.insert(leaf.indices.end(), {0, static_cast<uint16_t>(2 * f + 1), static_cast<uint16_t>(2 * f + 2)});
        leaf.faces = DigestRecords(count);
        for (uint32_t f = 0; f < count; ++f)
            leaf.list.push_back(static_cast<uint16_t>(f));
        leaf.Bind(0, count);
        return leaf;
    }

    /// The leaf of a made group, its arrays copied, its face records `faces`.
    DigestLeaf GroupLeaf(const CMapObjGroup& group, const Bytes& faces)
    {
        DigestLeaf leaf;
        const CAaBsp& bsp = group.m_cAaBspNodePtr1;
        const CAaBspNode& node = bsp.m_nodes[0];
        leaf.indices.assign(group.m_indices, group.m_indices + 3 * group.m_polyListSize);
        const uint32_t vertices = leaf.indices.empty() ? 0u : *std::max_element(leaf.indices.begin(), leaf.indices.end()) + 1u;
        leaf.vertices.assign(group.m_vertexList, group.m_vertexList + vertices);
        leaf.faces = faces;
        leaf.list.assign(bsp.m_nodeFaceIndices, bsp.m_nodeFaceIndices + node.m_faceStart + node.m_nFaces);
        leaf.Bind(node.m_faceStart, node.m_nFaces);
        return leaf;
    }

    alignas(8) uint8_t g_digestSelf[64];   ///< the cache a digest is made for: never read nor written

    /// One digest of `leaf` through `fn`, made over a pattern (0xCD): its bytes; whether the leaf, its arrays and the
    /// cache were left as they were.
    Bytes RunDigest(DigestFn fn, DigestLeaf& leaf, bool& inputsKept)
    {
        static CAaBspNodeDigest digest;
        std::memset(&digest, 0xCD, sizeof digest);
        std::memset(g_digestSelf, 0x5A, sizeof g_digestSelf);
        leaf.bsp.m_nodeFaceIndices = leaf.list.data();   // the list where the leaf now keeps it
        const DigestLeaf before = leaf;
        fn(reinterpret_cast<CAaBspDigestCache*>(g_digestSelf), nullptr, &digest, leaf.bsp, &leaf.node,
           reinterpret_cast<SMOPoly*>(leaf.faces.data()), leaf.vertices.data(), leaf.indices.data());
        inputsKept = leaf.faces == before.faces && leaf.indices == before.indices && leaf.list == before.list &&
                     std::memcmp(leaf.vertices.data(), before.vertices.data(), leaf.vertices.size() * sizeof(C3Vector)) == 0 &&
                     std::memcmp(&leaf.node, &before.node, sizeof leaf.node) == 0 &&
                     std::all_of(g_digestSelf, g_digestSelf + sizeof g_digestSelf, [](uint8_t b) { return b == 0x5A; });
        const auto* p = reinterpret_cast<const uint8_t*>(&digest);
        return Bytes(p, p + sizeof digest);
    }

    const CAaBspNodeDigest& AsDigest(const Bytes& bytes) { return *reinterpret_cast<const CAaBspNodeDigest*>(bytes.data()); }

    /// Every byte past what a digest names zero: its spare bytes, its vertices past m_nVertices, its faces past `faces`
    /// (m_faceIndices and m_faceVertexIndices) and its flags past `flags`.
    bool ZeroPast(const CAaBspNodeDigest& d, uint32_t faces, uint32_t flags)
    {
        auto zero = [](const void* from, size_t bytes) {
            const auto* p = static_cast<const uint8_t*>(from);
            return std::all_of(p, p + bytes, [](uint8_t b) { return b == 0; });
        };
        return d.unused_0005[0] == 0 && d.unused_245E[0] == 0 && d.unused_245E[1] == 0 &&
               zero(d.m_vertices + d.m_nVertices, (450 - d.m_nVertices) * sizeof(C3Vector)) &&
               zero(d.m_vertexIndices + d.m_nVertices, (450 - d.m_nVertices) * 2) &&
               zero(d.m_faceIndices + faces, (300 - faces) * 2) && zero(d.m_faceVertexIndices + 3 * faces, (900 - 3 * faces) * 2) &&
               zero(d.m_faceFlags + flags, (300 - flags) * 2);
    }

    /// A digest holding nothing but its leaf and `status`.
    bool OnlyStatus(const CAaBspNodeDigest& d, const DigestLeaf& leaf, uint8_t status)
    {
        return d.m_node == &leaf.node && d.m_status == status && d.m_nFaces == 0 && d.m_nVertices == 0 && ZeroPast(d, 0, 0);
    }

    /// A valid digest of `leaf` (record size `size`): every face in leaf order, its flags without the mark, each of its
    /// local vertices a copy of the group vertex it stands for, every group vertex once.
    bool ValidDigest(const CAaBspNodeDigest& d, const DigestLeaf& leaf, uint32_t size)
    {
        const uint32_t count = leaf.node.m_nFaces;
        bool ok = d.m_node == &leaf.node && d.m_status == 0 && d.m_nFaces == count && ZeroPast(d, count, count);
        for (uint32_t k = 0; ok && k < count; ++k)
        {
            const uint16_t face = leaf.list[leaf.node.m_faceStart + k];
            ok = d.m_faceIndices[k] == face && d.m_faceFlags[k] == (leaf.faces[size * face] & 0x7F);
            for (uint32_t c = 0; ok && c < 3; ++c)
            {
                const uint16_t local = d.m_faceVertexIndices[3 * k + c], vertex = leaf.indices[3u * face + c];
                ok = local < d.m_nVertices && d.m_vertexIndices[local] == vertex &&
                     std::memcmp(&d.m_vertices[local], &leaf.vertices[vertex], sizeof(C3Vector)) == 0;
            }
        }
        for (uint32_t i = 0; ok && i < d.m_nVertices; ++i)
            ok = std::count(d.m_vertexIndices, d.m_vertexIndices + d.m_nVertices, d.m_vertexIndices[i]) == 1;
        return ok;
    }

    void CleanroomDigest()
    {
        polyq::UseNatives(false);   // Wow.exe's own at its address
        const bind::PolyQuery savedQuery = bind::g_polyQuery;
        const DigestFn client = reinterpret_cast<DigestFn>(off::CAaBspDigestCache::GenerateDigest);
        const DigestFn ours = &native::CAaBspDigestCache_GenerateDigest;

        static CMapObj root;
        static CMapObjGroup group;
        Bytes rootFile, groupFile;
        MakeClientBox(root, rootFile, group, groupFile);
        const Bytes fileFaces = Records(group, 24);

        bool same = true, kept = true;
        auto compare = [&](DigestLeaf& leaf) {
            bool keptA = false, keptB = false;
            const Bytes a = RunDigest(ours, leaf, keptA);
            const Bytes b = RunDigest(client, leaf, keptB);
            same = same && a == b;
            kept = kept && keptA && keptB;
            return a;
        };

        // Each leaf in the group's query scope and outside any (both MOPY: 2 bytes a face).
        std::vector<DigestLeaf> boxLeaves;
        for (const Bytes& faces : LinkFlagSets(fileFaces))
            boxLeaves.push_back(GroupLeaf(group, faces));
        DigestLeaf empty = GridLeaf(0, 4), full = GridLeaf(300, 10), over = GridLeaf(301, 10), large = GridLeaf(9800, 70);
        DigestLeaf fan = FanLeaf(260);
        DigestLeaf repeat = GroupLeaf(group, LinkFlagSets(fileFaces)[3]);
        repeat.list = {5, 3, 5, 7, 3, 0};
        repeat.Bind(0, 6);

        bool expected = true;
        auto allLeaves = [&]() {
            for (DigestLeaf& leaf : boxLeaves)
            {
                const Bytes d = compare(leaf);
                expected = expected && ValidDigest(AsDigest(d), leaf, 2) && AsDigest(d).m_nVertices == 8;
            }
            const Bytes e = compare(empty), f = compare(full), o = compare(over), l = compare(large), r = compare(repeat);
            const Bytes s = compare(fan);
            const CAaBspNodeDigest& fd = AsDigest(s);
            // The fan: 449 vertices before face 224, its vertex 0 shared, 449 new, the next one past 450.
            const bool fanPartial = fd.m_node == &fan.node && fd.m_status == 2 && fd.m_nVertices == 450 && fd.m_nFaces == 224 &&
                                    fd.m_faceIndices[224] == 224 && fd.m_faceVertexIndices[3 * 224] == 0 &&
                                    fd.m_faceVertexIndices[3 * 224 + 1] == 449 && fd.m_vertexIndices[449] == 449 &&
                                    ZeroPast(fd, 225, 224) && fd.m_faceVertexIndices[3 * 224 + 2] == 0;
            expected = expected && OnlyStatus(AsDigest(e), empty, 0) && ValidDigest(AsDigest(f), full, 2) &&
                       OnlyStatus(AsDigest(o), over, 1) && OnlyStatus(AsDigest(l), large, 1) &&
                       ValidDigest(AsDigest(r), repeat, 2) && AsDigest(r).m_nVertices == 7 &&
                       std::equal(AsDigest(r).m_faceVertexIndices, AsDigest(r).m_faceVertexIndices + 3,
                                  AsDigest(r).m_faceVertexIndices + 6) &&
                       fanPartial;
        };
        bind::g_polyQuery = bind::PolyQuery{};   // outside any query scope: the client's 2 bytes a face
        allLeaves();
        {
            bind::PolyScope scope(&group);
            allLeaves();
        }
        Check(same, "GenerateDigest over MOPY faces: Wow.exe's 0x2460 bytes for the box leaf under every flag set, an empty "
                    "leaf, 300, 301 and 9,800 faces, more than 450 vertices and a repeated face, in a query scope and out");
        Check(kept, "GenerateDigest: the faces, vertices, vertex numbers, leaf and cache left as they were");
        Check(expected, "GenerateDigest: the faces in leaf order, their flags without 0x80, each vertex once by first use, "
                        "status 1 past 300 faces, status 2 at the 451st vertex with the digest kept so far, zero elsewhere");

        // MPY2 (ours alone): the low byte of each 4-byte record, without 0x80; the bits from 0x100 up not copied.
        static CMapObj wideRoot;
        static CMapObjGroup wideGroup;
        Bytes wideRootFile, wideGroupFile;
        MakeWideBox(wideRoot, wideRootFile, wideGroup, wideGroupFile);
        Bytes wideFaces = Records(wideGroup, 48);
        wideFaces[4 * 3] |= 0x80;   // face 3 marked by a running query
        DigestLeaf wide = GroupLeaf(wideGroup, wideFaces);
        bool wideKept = false;
        Bytes w;
        {
            bind::PolyScope scope(&wideGroup);
            w = RunDigest(ours, wide, wideKept);
        }
        const CAaBspNodeDigest& wd = AsDigest(w);
        bool wideFlags = wd.m_nFaces == 12;
        for (uint32_t k = 0; k < 12; ++k)
            wideFlags = wideFlags && wd.m_faceFlags[k] == (wd.m_faceIndices[k] == 9 ? 0x08 : 0x20);
        Check(wideKept && ValidDigest(wd, wide, 4) && wd.m_nVertices == 8 && wideFlags,
              "GenerateDigest over MPY2 faces: each face's low flags byte at 4 bytes a face, without 0x80 and 0x100");

        bind::g_polyQuery = savedQuery;
        bind::ReleaseRoot(&wideRoot);
    }
