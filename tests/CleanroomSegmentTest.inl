// SPDX-License-Identifier: GPL-3.0-or-later
// The native test's segment query face readers beside Wow.exe's own, called by address on the same inputs:
// BspQuery_Segment::operator() and GetFaceIndicesUsingCache, BspQuery_SegmentLink::operator(); then the cases where
// ours means to differ (MPY2 faces, LargeLeaves), checked against the expected result alone.
// Part of NativeStockTest.cpp: inside its anonymous namespace, after CleanroomQueriesTest.inl (MakeClientBox,
// MakeWideBox, Records, ClientTestFaces, LinkQuery, LinkRun, MarkedAsListed).

    struct TestSegment
    {
        C3Vector b, t;
    };
    const TestSegment kTestSegments[] = {
        {{-5, 0.25f, 0.5f}, {5, 0.25f, 0.5f}},     // through the box along x: face 11 at 3, face 7 at 7
        {{0.5f, -5, 0.25f}, {0.5f, 5, 0.25f}},     // along y
        {{0.25f, 0.5f, 5}, {0.25f, 0.5f, -5}},     // along -z
        {{-6, -1, -0.5f}, {6, 1.5f, 0.75f}},       // across
        {{10, 10, 10}, {12, 10, 10}},              // nowhere near
        {{0, 0.25f, 0.5f}, {5, 0.25f, 0.5f}},      // from inside: the faces behind at negative distances
        {{0, 0, 0}, {1, 0, 0}},                    // inside, its box reaching no face
    };

    uint16_t* ClientHitFaces() { return reinterpret_cast<uint16_t*>(off::BspQuery::hitFaces); }

    /// The face flag sets of the link queries: the file's (F_RENDER), F_COLLISION alone, F_DETAIL alone, a mix with
    /// 0x02 and visited marks, each over MOPY records whose material bytes are `materials` (repeated), or the file's.
    std::vector<Bytes> LinkFlagSets(const Bytes& fileFaces, const std::vector<uint8_t>& materials = {})
    {
        std::vector<Bytes> sets(4, fileFaces);
        const uint8_t mix[12] = {0x20, 0x08, 0x04, 0x00, 0x22, 0xA0, 0x28, 0x0C, 0x2A, 0x84, 0x20, 0x08};
        for (size_t f = 0; f < 12; ++f)
        {
            sets[1][2 * f] = 0x08, sets[2][2 * f] = 0x04, sets[3][2 * f] = mix[f];
            for (Bytes& set : sets)
                set[2 * f + 1] = materials.empty() ? set[2 * f + 1] : materials[f % materials.size()];
        }
        return sets;
    }

    // ---- BspQuery_Segment::operator() and GetFaceIndicesUsingCache ----

    using SegmentFaceFn = void(__fastcall*)(BspQuery_Segment*, void*, uint16_t);
    using SegmentCacheFn = bool(__fastcall*)(BspQuery_Segment*, void*, const CAaBsp&, const CAaBspNode*);

    int32_t g_segmentOverflow = 0;   ///< the word a segment query's m_overflowFlags points at
    float g_segmentHitT = 0.0f;      ///< the caller's segment fraction a segment query's m_hitT points at

    /// A segment query over a group as the client starts one: the caller's fraction `hitT` (m_maxT that much of the
    /// segment), `origHitT` its starting value, the root's materials, the overflow word given or not.
    BspQuery_Segment SegmentQuery(const CMapObjGroup& group, const TestSegment& s, uint16_t ignore, float hitT, float origHitT,
                                  bool overflowWord)
    {
        BspQuery_Segment q;
        std::memset(&q, 0, sizeof q);
        q.m_overflowFlags = overflowWord ? &g_segmentOverflow : nullptr;
        q.m_faces = group.m_polyList, q.m_vertexList = group.m_vertexList, q.m_indices = group.m_indices;
        q.m_hitT = &g_segmentHitT;
        q.m_origHitT = origHitT;
        q.m_seg.b = s.b, q.m_seg.t = s.t;
        const C3Vector d{s.t.x - s.b.x, s.t.y - s.b.y, s.t.z - s.b.z};
        const float length = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
        q.m_ray.origin = s.b;
        q.m_ray.dir = {d.x / length, d.y / length, d.z / length};
        q.m_oosegMag = 1.0f / length;
        q.m_maxT = hitT * length;
        q.m_materials = group.m_parent->m_materialList;
        q.m_faceIgnoreFlags = ignore;
        return q;
    }

    /// What one leaf through a segment reader leaves behind.
    struct SegmentRun
    {
        bool result = false;
        BspQuery_Segment query{};
        float hitT = 0.0f;
        Bytes faces;                  ///< the group's face records
        uint32_t tested = 0, hits = 0;
        uint16_t clientHit = 0;       ///< Wow.exe's hitFaces[0]
        uint16_t ourHit = 0;          ///< our g_hitFaces[0]
        int32_t overflow = 0;
        bool clientListKept = true;   ///< Wow.exe's tested list as it was (checked for ours)
        std::vector<uint16_t> listed; ///< the faces this call added to the tested list, in order
        bool operator==(const SegmentRun& o) const
        {
            return result == o.result && std::memcmp(&query, &o.query, sizeof query) == 0 &&
                   std::memcmp(&hitT, &o.hitT, sizeof hitT) == 0 && faces == o.faces && tested == o.tested && hits == o.hits &&
                   clientHit == o.clientHit && overflow == o.overflow && listed == o.listed;
        }
    };

    /// One leaf of `group` from the same start through `byFace` (each face of the leaf in its order) or `byLeaf` (the
    /// leaf at once, an emptied digest cache or none): its faces, the counters, the caller's fraction at `hitT`.
    SegmentRun RunSegment(SegmentFaceFn byFace, SegmentCacheFn byLeaf, bool client, CMapObjGroup& group, const Bytes& faces,
                          BspQuery_Segment query, float hitT, uint32_t start, bool cache)
    {
        constexpr uint16_t kUnset = 0xBEEF;
        const uint32_t records = static_cast<uint32_t>(faces.size());
        std::memcpy(group.m_polyList, faces.data(), records);
        if (byLeaf)
            polyq::UseDigestCache(cache);
        Global<uint32_t>(off::BspQuery::testFaceSub) = start;
        Global<uint32_t>(off::BspQuery::hitFaceSub) = 77;
        ClientHitFaces()[0] = kUnset, bind::g_hitFaces[0] = kUnset;
        const uint32_t clientRoom = std::min<uint32_t>(start + 16, bind::kClientQueryFaces);
        if (!client)
            std::fill(ClientTestFaces() + std::min(start, clientRoom), ClientTestFaces() + clientRoom, kUnset);
        g_segmentOverflow = 0;
        g_segmentHitT = hitT;
        SegmentRun run;
        {
            bind::PolyScope scope(&group);
            const CAaBsp& bsp = group.m_cAaBspNodePtr1;
            const CAaBspNode* leaf = bsp.m_nodes;
            if (byLeaf)
                run.result = byLeaf(&query, nullptr, bsp, leaf);
            else
                for (uint32_t i = 0; i < leaf->m_nFaces; ++i)
                    byFace(&query, nullptr, bsp.m_nodeFaceIndices[leaf->m_faceStart + i]);
        }
        run.query = query;
        run.hitT = g_segmentHitT;
        run.faces = Records(group, records);
        run.tested = Global<uint32_t>(off::BspQuery::testFaceSub);
        run.hits = Global<uint32_t>(off::BspQuery::hitFaceSub);
        run.clientHit = ClientHitFaces()[0], run.ourHit = bind::g_hitFaces[0];
        run.overflow = g_segmentOverflow;
        if (!client)
            run.clientListKept = std::all_of(ClientTestFaces() + std::min(start, clientRoom), ClientTestFaces() + clientRoom,
                                             [](uint16_t f) { return f == kUnset; });
        const uint16_t* list = client ? ClientTestFaces() : bind::g_testFaces;
        const uint32_t room = client ? bind::kClientQueryFaces : bind::kQueryFaces;
        for (uint32_t i = start; i < run.tested && i < room; ++i)
            run.listed.push_back(list[i]);
        return run;
    }

    /// Each face listed carries the mark at `size` bytes a face; every other byte of the records as it was.
    bool SegmentMarked(const Bytes& before, const SegmentRun& run, uint32_t size)
    {
        Bytes expected = before;
        for (uint16_t f : run.listed)
            expected[static_cast<size_t>(f) * size] |= 0x80;
        return run.faces == expected;
    }

    void CleanroomSegment()
    {
        polyq::UseNatives(false);   // Wow.exe's own at its address, its digests made by Wow.exe's GenerateDigest
        const bool savedLarge = bind::g_features.largeLeaves;
        const SegmentFaceFn clientFace = reinterpret_cast<SegmentFaceFn>(off::BspQuery_Segment::operator_call);
        const SegmentCacheFn clientLeaf = reinterpret_cast<SegmentCacheFn>(off::BspQuery_Segment::GetFaceIndicesUsingCache);
        const SegmentFaceFn ourFace = &native::BspQuery_Segment_operator;
        const SegmentCacheFn ourLeaf = &native::BspQuery_Segment_GetFaceIndicesUsingCache;

        static CMapObj root;
        static CMapObjGroup group;
        Bytes rootFile, groupFile;
        MakeClientBox(root, rootFile, group, groupFile);
        const Bytes fileFaces = Records(group, 24);
        SMOMaterial* materials = root.m_materialList;

        // Materials 0 to 2 (odd and even) and none (0xFF) over every flag set; two sets of blend modes.
        std::vector<Bytes> flagSets = LinkFlagSets(fileFaces, {0, 1, 2, 0xFF});
        flagSets.push_back(fileFaces);
        const uint32_t blends[2][3] = {{0, 1, 2}, {3, 0, 0}};

        bind::g_features.largeLeaves = false;
        bool same = true, kept = true;
        auto compare = [&](const Bytes& faces, const BspQuery_Segment& q, float hitT, uint32_t start, bool cache, bool leaf) {
            const SegmentRun a = RunSegment(leaf ? nullptr : ourFace, leaf ? ourLeaf : nullptr, false, group, faces, q, hitT, start, cache);
            const SegmentRun b =
                RunSegment(leaf ? nullptr : clientFace, leaf ? clientLeaf : nullptr, true, group, faces, q, hitT, start, cache);
            same = same && a == b;
            kept = kept && a.clientListKept && (a.hits != 1 || a.ourHit == a.clientHit);
            return a;
        };
        for (bool leaf : {false, true})
            for (const auto& blend : blends)
            {
                for (uint32_t m = 0; m < 3; ++m)
                    materials[m].m_blendMode = blend[m];
                for (const Bytes& faces : flagSets)
                    for (const TestSegment& s : kTestSegments)
                        for (uint16_t ignore : {uint16_t{0x80}, uint16_t{0x82}, uint16_t{0x180}, uint16_t{0x280}})
                            compare(faces, SegmentQuery(group, s, ignore, 1.0f, 1.0f, true), 1.0f, 0, true, leaf);
            }
        for (uint32_t m = 0; m < 3; ++m)
            materials[m].m_blendMode = 0;

        bool found = true, exact = true, clamped = true;
        for (bool leaf : {false, true})
        {
            // Along x: the 12 faces tested, face 11 the hit at 3 (0.3 of the segment).
            const SegmentRun x = compare(fileFaces, SegmentQuery(group, kTestSegments[0], 0x80, 1.0f, 1.0f, true), 1.0f, 0, true, leaf);
            found = found && x.result == leaf && x.listed.size() == 12 && x.hits == 1 && x.clientHit == 11 && x.ourHit == 11 &&
                    std::fabs(x.hitT - 0.3f) < 1e-5f && std::fabs(x.query.m_maxT - 3) < 1e-4f && SegmentMarked(fileFaces, x, 2);
            // m_maxT at the exact distance of the nearest face found: the face still taken.
            for (const TestSegment& s : kTestSegments)
            {
                const BspQuery_Segment q = SegmentQuery(group, s, 0x80, 1.0f, 1.0f, true);
                const SegmentRun first = RunSegment(leaf ? nullptr : ourFace, leaf ? ourLeaf : nullptr, false, group, fileFaces, q, 1.0f,
                                                    0, true);
                if (first.hits != 1)
                    continue;
                BspQuery_Segment atHit = q;
                atHit.m_maxT = first.query.m_maxT;
                const SegmentRun again = compare(fileFaces, atHit, 1.0f, 0, true, leaf);
                exact = exact && again.hits == 1 && again.ourHit == first.ourHit;
            }
            // m_origHitT below the fraction found: the caller's fraction brought back to it.
            const SegmentRun low =
                compare(fileFaces, SegmentQuery(group, kTestSegments[0], 0x80, 1.0f, 0.1f, true), 1.0f, 0, true, leaf);
            clamped = clamped && low.hitT == 0.1f && low.ourHit == 11;
            // The client's test limit: 8,191 and 8,192 faces already tested, the overflow word given or not.
            for (uint32_t start : {100u, 8191u, 8192u})
                for (bool word : {true, false})
                    compare(fileFaces, SegmentQuery(group, kTestSegments[0], 0x80, 1.0f, 1.0f, word), 1.0f, start, true, leaf);
        }
        // No digest cache: false, nothing written.
        const SegmentRun noCache =
            compare(fileFaces, SegmentQuery(group, kTestSegments[0], 0x80, 1.0f, 1.0f, true), 1.0f, 0, false, true);
        Check(found, "the segment query along x through ours, face by face and by digest: 12 faces tested, face 11 hit at 0.3");
        Check(exact && clamped, "the segment query: a face at exactly m_maxT taken; the fraction brought back to m_origHitT");
        Check(!noCache.result && noCache.tested == 0 && noCache.hits == 77 && noCache.faces == fileFaces,
              "Segment::GetFaceIndicesUsingCache without a digest cache: false, nothing written");
        Check(same, "Segment::operator() and GetFaceIndicesUsingCache over MOPY faces: Wow.exe's query, fraction, faces, "
                    "counters, hit, overflow word and tested faces (every flag, material, blend, segment and start count)");
        Check(kept, "the segment readers: Wow.exe's tested list never written by ours, our hit mirrored into Wow.exe's");

        // LargeLeaves (ours alone): past the client's 8,192 the faces still tested; at 65,536 the overflow bit.
        bind::g_features.largeLeaves = true;
        bool large = true;
        for (bool leaf : {false, true})
        {
            const BspQuery_Segment q = SegmentQuery(group, kTestSegments[0], 0x80, 1.0f, 1.0f, true);
            const SegmentFaceFn f = leaf ? nullptr : ourFace;
            const SegmentCacheFn l = leaf ? ourLeaf : nullptr;
            const SegmentRun past = RunSegment(f, l, false, group, fileFaces, q, 1.0f, 8192, true);
            const SegmentRun last = RunSegment(f, l, false, group, fileFaces, q, 1.0f, 0x10000 - 6, true);
            const SegmentRun full = RunSegment(f, l, false, group, fileFaces, q, 1.0f, 0x10000, true);
            large = large && past.tested == 8192 + 12 && past.listed.size() == 12 && past.ourHit == 11 && past.overflow == 0 &&
                    SegmentMarked(fileFaces, past, 2) && last.tested == 0x10000 && last.listed.size() == 6 && last.overflow == 1 &&
                    SegmentMarked(fileFaces, last, 2) && full.tested == 0x10000 && full.listed.empty() && full.overflow == 1 &&
                    full.faces == fileFaces && full.hits == 77;
        }
        Check(large, "the segment readers with LargeLeaves: 12 faces tested past 8,192, the overflow bit at 65,536");

        // MPY2 (ours alone, the natives' digests): marks at 4 bytes a face, faces 10 and 11 (material 300) opaque.
        polyq::UseNatives(true);
        bind::g_features.largeLeaves = false;
        static CMapObj wideRoot;
        static CMapObjGroup wideGroup;
        Bytes wideRootFile, wideGroupFile;
        MakeWideBox(wideRoot, wideRootFile, wideGroup, wideGroupFile);
        const Bytes wideFaces = Records(wideGroup, 48);
        wideRoot.m_materialList[1].m_blendMode = 1;   // faces 0 to 8 blended
        bool wide = true;
        for (bool leaf : {false, true})
        {
            const SegmentFaceFn f = leaf ? nullptr : ourFace;
            const SegmentCacheFn l = leaf ? ourLeaf : nullptr;
            // Blended faces ignored, along x: faces 9 to 11 tested, face 11 hit at 3.
            const SegmentRun opaque = RunSegment(f, l, false, wideGroup, wideFaces,
                                                 SegmentQuery(wideGroup, kTestSegments[0], 0x180, 1.0f, 1.0f, true), 1.0f, 0, true);
            // Opaque faces ignored, along -x: faces 0 to 8 tested, face 7 hit at 3.
            const TestSegment back{kTestSegments[0].t, kTestSegments[0].b};
            const SegmentRun blended = RunSegment(f, l, false, wideGroup, wideFaces,
                                                  SegmentQuery(wideGroup, back, 0x280, 1.0f, 1.0f, true), 1.0f, 0, true);
            wide = wide && opaque.listed == std::vector<uint16_t>{9, 10, 11} && opaque.ourHit == 11 &&
                   std::fabs(opaque.hitT - 0.3f) < 1e-5f && SegmentMarked(wideFaces, opaque, 4) &&
                   blended.listed == std::vector<uint16_t>{0, 1, 2, 3, 4, 5, 6, 7, 8} && blended.ourHit == 7 &&
                   std::fabs(blended.hitT - 0.3f) < 1e-5f && SegmentMarked(wideFaces, blended, 4);
        }
        Check(wide, "the segment readers over MPY2 faces: marked at 4 bytes a face, material 300 opaque, the nearest face hit");

        polyq::UseNatives(false);
        polyq::UseDigestCache(false);
        std::memcpy(group.m_polyList, fileFaces.data(), fileFaces.size());
        Global<uint32_t>(off::BspQuery::testFaceSub) = 0, Global<uint32_t>(off::BspQuery::hitFaceSub) = 0;
        bind::g_features.largeLeaves = savedLarge;
        bind::ReleaseRoot(&wideRoot);
    }

    // ---- BspQuery_SegmentLink::operator() ----

    using LinkFaceFn = void(__fastcall*)(BspQuery_SegmentLink*, void*, uint16_t);

    /// One leaf of `group` through `fn`, face by face in the leaf's order, from the same start: as RunLink.
    LinkRun RunLinkFaces(LinkFaceFn fn, bool client, CMapObjGroup& group, const Bytes& faces, BspQuery_SegmentLink query,
                         uint32_t start)
    {
        const uint32_t records = static_cast<uint32_t>(faces.size());
        std::memcpy(group.m_polyList, faces.data(), records);
        Global<uint32_t>(off::BspQuery::testFaceSub) = start;
        Global<uint32_t>(off::BspQuery::hitFaceSub) = 77;
        g_linkOverflow = 0;
        LinkRun run;
        {
            bind::PolyScope scope(&group);
            const CAaBsp& bsp = group.m_cAaBspNodePtr1;
            const CAaBspNode* leaf = bsp.m_nodes;
            for (uint32_t i = 0; i < leaf->m_nFaces; ++i)
                fn(&query, nullptr, bsp.m_nodeFaceIndices[leaf->m_faceStart + i]);
        }
        run.query = query;
        run.faces = Records(group, records);
        run.tested = Global<uint32_t>(off::BspQuery::testFaceSub);
        run.hits = Global<uint32_t>(off::BspQuery::hitFaceSub);
        run.overflow = g_linkOverflow;
        const uint16_t* list = client ? ClientTestFaces() : bind::g_testFaces;
        const uint32_t room = client ? bind::kClientQueryFaces : bind::kQueryFaces;
        for (uint32_t i = start; i < run.tested && i < room; ++i)
            run.listed.push_back(list[i]);
        return run;
    }

    void CleanroomLinkFaces()
    {
        polyq::UseNatives(false);   // Wow.exe's own at its address
        const bool savedLarge = bind::g_features.largeLeaves;
        const LinkFaceFn client = reinterpret_cast<LinkFaceFn>(off::BspQuery_SegmentLink::operator_call);
        const LinkFaceFn ours = &native::BspQuery_SegmentLink_operator;

        static CMapObj root;
        static CMapObjGroup group;
        Bytes rootFile, groupFile;
        MakeClientBox(root, rootFile, group, groupFile);
        const Bytes fileFaces = Records(group, 24);
        std::vector<Bytes> flagSets = LinkFlagSets(fileFaces);
        for (size_t f = 0; f < 12; ++f)
            flagSets[3][2 * f + 1] = static_cast<uint8_t>(f * 5);   // the mix over varied material bytes

        bind::g_features.largeLeaves = false;
        bool same = true, overflowSame = true;
        auto compare = [&](const Bytes& faces, const TestSegment& s, uint32_t ignore, uint32_t start) {
            const BspQuery_SegmentLink q = LinkQuery(group, s.b, s.t, ignore);
            const LinkRun a = RunLinkFaces(ours, false, group, faces, q, start);
            const LinkRun b = RunLinkFaces(client, true, group, faces, q, start);
            same = same && a == b;
            overflowSame = overflowSame && a.overflow == b.overflow && a.overflow == 0;
            return a;
        };
        for (const Bytes& faces : flagSets)
            for (const TestSegment& s : kTestSegments)
                for (uint32_t ignore : {0x82u, 0x00u})
                    compare(faces, s, ignore, 0);
        for (uint32_t start : {100u, 8191u, 8192u})
            compare(fileFaces, kTestSegments[0], 0x82, start);
        const LinkRun alongX = compare(fileFaces, kTestSegments[0], 0x82, 0);
        Check(alongX.query.m_interiorFace == 11 && alongX.query.m_groundFace == 11 && alongX.listed.size() == 12 &&
                  MarkedAsListed(fileFaces, alongX, 2) && alongX.hits == 77,
              "SegmentLink::operator() along x through ours: 12 faces tested, face 11 the nearest interior and ground face");
        Check(same, "SegmentLink::operator() over MOPY faces: Wow.exe's query, faces, counters and tested faces (every flag "
                    "mix, segment and start count)");
        Check(overflowSame, "SegmentLink::operator(): the word behind m_overflowFlags never written");

        // LargeLeaves (ours alone): past the client's 8,192 the faces still tested, up to 65,536 without a trace.
        bind::g_features.largeLeaves = true;
        const BspQuery_SegmentLink q = LinkQuery(group, kTestSegments[0].b, kTestSegments[0].t, 0x82);
        const LinkRun past = RunLinkFaces(ours, false, group, fileFaces, q, 8192);
        const LinkRun full = RunLinkFaces(ours, false, group, fileFaces, q, 0x10000);
        Check(past.tested == 8192 + 12 && past.listed.size() == 12 && past.query.m_interiorFace == 11 &&
                  MarkedAsListed(fileFaces, past, 2) && full.tested == 0x10000 && full.faces == fileFaces &&
                  full.query.m_interiorFace == -1 && full.overflow == 0,
              "SegmentLink::operator() with LargeLeaves: 12 faces tested past 8,192, none at 65,536, no overflow written");

        // MPY2 (ours alone): marks at 4 bytes a face, face 11 found 3 along the segment.
        bind::g_features.largeLeaves = false;
        static CMapObj wideRoot;
        static CMapObjGroup wideGroup;
        Bytes wideRootFile, wideGroupFile;
        MakeWideBox(wideRoot, wideRootFile, wideGroup, wideGroupFile);
        const Bytes wideFaces = Records(wideGroup, 48);
        const LinkRun wide =
            RunLinkFaces(ours, false, wideGroup, wideFaces, LinkQuery(wideGroup, kTestSegments[0].b, kTestSegments[0].t, 0x82), 0);
        Check(wide.listed.size() == 12 && MarkedAsListed(wideFaces, wide, 4) && wide.query.m_interiorFace == 11 &&
                  wide.query.m_groundFace == 11 && std::fabs(wide.query.m_interiorT - 3) < 1e-4f,
              "SegmentLink::operator() over MPY2 faces: marked at 4 bytes a face, face 11 found 3 along the segment");

        std::memcpy(group.m_polyList, fileFaces.data(), fileFaces.size());
        Global<uint32_t>(off::BspQuery::testFaceSub) = 0, Global<uint32_t>(off::BspQuery::hitFaceSub) = 0;
        bind::g_features.largeLeaves = savedLarge;
        bind::ReleaseRoot(&wideRoot);
    }
