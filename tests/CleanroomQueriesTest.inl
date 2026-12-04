// SPDX-License-Identifier: GPL-3.0-or-later
// The native test's query replacements beside Wow.exe's own, called by address on the same inputs: BspQuery's end
// (the visited marks taken back), CMapObjDef::GetGroundType, BspQuery_SegmentLink::GetFaceIndicesUsingCache; then the
// cases where ours means to differ (MPY2 faces, LargeLeaves), checked against the expected result alone.
// Part of NativeStockTest.cpp: inside its anonymous namespace, after NativeQueries.inl (Global).

    /// A client root (three materials) and its box group (Layout::Client: MOPY, MOCV) made by the natives, the group
    /// in slot 0 of a root whose groups are loaded.
    void MakeClientBox(CMapObj& root, Bytes& rootFile, CMapObjGroup& group, Bytes& groupFile)
    {
        rootFile = MakeRoot(true, false, false, 2);
        std::memset(&root, 0, sizeof root);
        root.m_pWmoData = rootFile.data();
        root.m_wmoFileSize = static_cast<int32_t>(rootFile.size());
        InitList(root);
        native::CMapObj_Load(&root, nullptr);
        native::CMapObj_CreateMaterials(&root, nullptr);
        groupFile = MakeBox(Layout::Client);
        std::memset(&group, 0, sizeof group);
        group.m_parent = &root;
        group.m_filePtr = groupFile.data();
        group.m_fileSize = static_cast<int32_t>(groupFile.size());
        root.m_mapObjGroupArray[0] = &group;
        root.m_isGroupLoaded = 1;
        native::CMapObjGroup_Create(&group, nullptr);
    }

    /// A newer root and its box group with MPY2 faces (Layout::Wide), as MakeClientBox.
    void MakeWideBox(CMapObj& root, Bytes& rootFile, CMapObjGroup& group, Bytes& groupFile)
    {
        rootFile = MakeNewerRoot(1);
        std::memset(&root, 0, sizeof root);
        root.m_pWmoData = rootFile.data();
        root.m_wmoFileSize = static_cast<int32_t>(rootFile.size());
        std::strcpy(root.m_wmoName, "world\\wmo\\x\\cleanroom.wmo");
        InitList(root);
        native::CMapObj_Load(&root, nullptr);
        native::CMapObj_CreateMaterials(&root, nullptr);
        groupFile = MakeBox(Layout::Wide);
        std::memset(&group, 0, sizeof group);
        group.m_parent = &root;
        group.m_filePtr = groupFile.data();
        group.m_fileSize = static_cast<int32_t>(groupFile.size());
        root.m_mapObjGroupArray[0] = &group;
        root.m_isGroupLoaded = 1;
        native::CMapObjGroup_Create(&group, nullptr);
    }

    uint16_t* ClientTestFaces() { return reinterpret_cast<uint16_t*>(off::BspQuery::testFaces); }

    /// The first `size` bytes of a group's face records.
    Bytes Records(const CMapObjGroup& group, size_t size)
    {
        const auto* p = reinterpret_cast<const uint8_t*>(group.m_polyList);
        return Bytes(p, p + size);
    }

    // ---- BspQuery::~BspQuery ----

    using QueryEndFn = void(__fastcall*)(BspQuery*, void*);

    /// Face records of `count` faces at `size` bytes: varied flags, half of them carrying the visited mark (0x80).
    Bytes MarkedFaces(uint32_t count, uint32_t size)
    {
        Bytes faces(static_cast<size_t>(count) * size);
        for (size_t i = 0; i < faces.size(); ++i)
            faces[i] = static_cast<uint8_t>(i * 29 + 3);
        for (uint32_t f = 0; f < count; ++f)
            faces[static_cast<size_t>(f) * size] = static_cast<uint8_t>((f * 13 + 1) | (f % 2 ? 0x80 : 0x00));
        return faces;
    }

    /// One query end over `faces` with `list` as the tested faces (ours read from our list, Wow.exe's from its own):
    /// the faces after it; the counters after it in `tested` and `hits`.
    Bytes EndQuery(QueryEndFn end, Bytes faces, const std::vector<uint16_t>& list, uint32_t hitsBefore, uint32_t& tested,
                   uint32_t& hits)
    {
        std::copy(list.begin(), list.end(), bind::g_testFaces);
        std::copy(list.begin(), list.begin() + std::min<size_t>(list.size(), bind::kClientQueryFaces), ClientTestFaces());
        Global<uint32_t>(off::BspQuery::testFaceSub) = static_cast<uint32_t>(list.size());
        Global<uint32_t>(off::BspQuery::hitFaceSub) = hitsBefore;
        BspQuery query{};
        query.m_faces = reinterpret_cast<SMOPoly*>(faces.data());
        end(&query, nullptr);
        tested = Global<uint32_t>(off::BspQuery::testFaceSub);
        hits = Global<uint32_t>(off::BspQuery::hitFaceSub);
        return faces;
    }

    void CleanroomQueryEnd()
    {
        polyq::UseNatives(false);   // Wow.exe's own at its address
        const bind::PolyQuery savedQuery = bind::g_polyQuery;
        const QueryEndFn client = reinterpret_cast<QueryEndFn>(off::BspQuery::dtor);
        const QueryEndFn ours = &native::BspQuery_dtor;

        // MOPY: the same faces and counters as Wow.exe's for lists of 0 to 8,192 faces, with repeats.
        bind::g_polyQuery.size = 2;
        const Bytes start = MarkedFaces(3000, 2);
        bool same = true, unmarked = true, untouched = true;
        for (uint32_t n : {0u, 1u, 2u, 100u, 4097u, 8191u, 8192u})
        {
            std::vector<uint16_t> list(n);
            for (uint32_t i = 0; i < n; ++i)
                list[i] = static_cast<uint16_t>((i * 37 + i / 5) % 3000);
            if (n >= 2)
                list[1] = list[0];
            const std::vector<uint16_t> hitsBefore(bind::g_hitFaces, bind::g_hitFaces + bind::kQueryFaces);
            uint32_t testedA, hitsA, testedB, hitsB;
            const Bytes a = EndQuery(ours, start, list, 0x1234 + n, testedA, hitsA);
            untouched = untouched && std::equal(list.begin(), list.end(), bind::g_testFaces) &&
                        std::equal(hitsBefore.begin(), hitsBefore.end(), bind::g_hitFaces) &&
                        std::equal(list.begin(), list.begin() + std::min<size_t>(n, bind::kClientQueryFaces), ClientTestFaces());
            const Bytes b = EndQuery(client, start, list, 0x1234 + n, testedB, hitsB);
            same = same && a == b && testedA == 0 && hitsA == 0 && testedB == 0 && hitsB == 0;
            Bytes want = start;
            for (uint16_t f : list)
                want[2u * f] &= 0x7F;
            unmarked = unmarked && a == want;
        }
        Check(same, "BspQuery::~BspQuery over MOPY faces: Wow.exe's faces and zeroed counters, 0 to 8,192 faces, repeats");
        Check(unmarked, "BspQuery::~BspQuery over MOPY faces: each listed face's mark taken off, nothing else changed");
        Check(untouched, "BspQuery::~BspQuery: neither our face lists nor Wow.exe's written");

        // MPY2 (ours alone): the mark taken off the byte at 4 x face, every other byte as it was.
        bind::g_polyQuery.size = 4;
        const Bytes wide = MarkedFaces(3000, 4);
        std::vector<uint16_t> list(500);
        for (uint32_t i = 0; i < 500; ++i)
            list[i] = static_cast<uint16_t>((i * 7) % 3000);
        uint32_t tested, hits;
        Bytes after = EndQuery(ours, wide, list, 9, tested, hits);
        Bytes expected = wide;
        for (uint16_t f : list)
            expected[4u * f] &= 0x7F;
        Check(after == expected && tested == 0 && hits == 0,
              "BspQuery::~BspQuery over MPY2 faces: each mark taken off at 4 bytes a face");

        // Past the client's 8,192 (ours alone): every one of 65,536 faces unmarked.
        bind::g_polyQuery.size = 2;
        const Bytes all = MarkedFaces(0x10000, 2);
        list.resize(0x10000);
        for (uint32_t i = 0; i < 0x10000; ++i)
            list[i] = static_cast<uint16_t>(i);
        after = EndQuery(ours, all, list, 0, tested, hits);
        expected = all;
        for (uint32_t f = 0; f < 0x10000; ++f)
            expected[2u * f] &= 0x7F;
        Check(after == expected && tested == 0 && hits == 0, "BspQuery::~BspQuery past 8,192 tested faces: all 65,536 unmarked");

        // Our list read, Wow.exe's ignored: faces only Wow.exe's list names keep their mark.
        list.assign({1, 3, 5});
        Bytes faces = MarkedFaces(16, 2);
        std::copy(list.begin(), list.end(), bind::g_testFaces);
        const uint16_t otherList[3] = {7, 9, 11};
        std::copy(otherList, otherList + 3, ClientTestFaces());
        Global<uint32_t>(off::BspQuery::testFaceSub) = 3;
        BspQuery query{};
        query.m_faces = reinterpret_cast<SMOPoly*>(faces.data());
        native::BspQuery_dtor(&query, nullptr);
        expected = MarkedFaces(16, 2);
        for (uint16_t f : list)
            expected[2u * f] &= 0x7F;
        Check(faces == expected, "BspQuery::~BspQuery reads our face list, never Wow.exe's");
        bind::g_polyQuery = savedQuery;
    }

    // ---- CMapObjDef::GetGroundType ----

    using GroundTypeFn = int32_t(__fastcall*)(CMapObjDef*, void*, uint32_t, uint16_t);

    /// A ground type through `fn`, guarded: false when it faults.
    bool RawGroundType(GroundTypeFn fn, CMapObjDef* def, uint32_t group, uint16_t face, int32_t* out)
    {
        WXL_SEH_TRY(wxl::seh::Catch::Any)
        {
            *out = fn(def, nullptr, group, face);
        }
        WXL_SEH_EXCEPT
        {
            return false;
        }
        return true;
    }

    void CleanroomGroundType()
    {
        stock::Unstub(off::CMapObjDef::GetGroundType);
        const GroundTypeFn client = reinterpret_cast<GroundTypeFn>(off::CMapObjDef::GetGroundType);
        const GroundTypeFn ours = &native::CMapObjDef_GetGroundType;

        static CMapObj root;
        static CMapObjGroup group;
        Bytes rootFile, groupFile;
        MakeClientBox(root, rootFile, group, groupFile);
        const uint32_t ground[3] = {7, 0x80000005u, 42};   // one past INT32_MAX: negative once converted
        for (uint32_t m = 0; m < 3; ++m)
            root.m_materialList[m].m_groundType = ground[m];
        for (uint32_t f = 0; f < 12; ++f)
            group.m_polyList[f].m_materialId = static_cast<uint8_t>(f % 3);
        static CMapObjDef def;
        std::memset(&def, 0, sizeof def);
        def.m_owner = &root;

        bool same = true, expected = true;
        auto compare = [&](uint32_t g, uint16_t f, int32_t want) {
            int32_t a = 0x5A5A5A5A, b = 0x5A5A5A5A;
            const bool ranA = RawGroundType(ours, &def, g, f, &a), ranB = RawGroundType(client, &def, g, f, &b);
            same = same && ranA && ranB && a == b;
            expected = expected && a == want;
        };
        for (uint16_t f = 0; f < 12; ++f)
            compare(0, f, static_cast<int32_t>(ground[f % 3]));
        compare(0, 12, -1);
        compare(0, 0xFFFF, -1);
        root.m_isGroupLoaded = 0;
        compare(0, 0, -1);            // the root's groups not loaded
        root.m_isGroupLoaded = 1;
        Check(same, "GetGroundType over MOPY faces: Wow.exe's result for every face and material, past the faces and "
                    "for a root whose groups are not loaded");
        Check(expected, "GetGroundType over MOPY faces: each face's material ground type, -1 past the faces or not loaded");

        // MPY2 (ours alone): MOQG's where the face is flagged for it, else the u16 material's, -1 past the materials.
        static CMapObj wideRoot;
        static CMapObjGroup wideGroup;
        Bytes wideRootFile, wideGroupFile;
        MakeWideBox(wideRoot, wideRootFile, wideGroup, wideGroupFile);
        def.m_owner = &wideRoot;
        const int32_t g0 = ours(&def, nullptr, 0, 0), g9 = ours(&def, nullptr, 0, 9), g10 = ours(&def, nullptr, 0, 10),
                      g11 = ours(&def, nullptr, 0, 11), g12 = ours(&def, nullptr, 0, 12);
        auto* records = reinterpret_cast<uint8_t*>(wideGroup.m_polyList);
        records[4 * 10 + 1] &= static_cast<uint8_t>(~0x01);   // face 10 without 0x100: MOQG ignored, material 300
        const int32_t g10Unflagged = ours(&def, nullptr, 0, 10);
        records[4 * 10 + 1] |= 0x01;
        Check(g0 == static_cast<int32_t>(wideRoot.m_materialList[1].m_groundType) && g9 == -1 && g10 == 77 && g11 == 88 &&
                  g12 == -1 && g10Unflagged == -1,
              "GetGroundType over MPY2 faces: material 1's, none for 0xFFFF, MOQG's 77 and 88, -1 for 300 unflagged");
        bind::ReleaseRoot(&wideRoot);
    }

    // ---- BspQuery_SegmentLink::GetFaceIndicesUsingCache ----

    using LinkCacheFn = bool(__fastcall*)(BspQuery_SegmentLink*, void*, const CAaBsp&, const CAaBspNode*);

    int32_t g_linkOverflow = 0;   ///< the word a query's m_overflowFlags points at

    /// A segment link query over a group as the client starts one: the whole segment, nothing found yet.
    BspQuery_SegmentLink LinkQuery(const CMapObjGroup& group, const C3Vector& b, const C3Vector& t, uint32_t ignore)
    {
        BspQuery_SegmentLink q;
        std::memset(&q, 0, sizeof q);
        q.m_overflowFlags = &g_linkOverflow;
        q.m_faces = group.m_polyList, q.m_vertexList = group.m_vertexList, q.m_indices = group.m_indices;
        q.m_seg.b = b, q.m_seg.t = t;
        const C3Vector d{t.x - b.x, t.y - b.y, t.z - b.z};
        const float length = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
        q.m_ray.origin = b;
        q.m_ray.dir = {d.x / length, d.y / length, d.z / length};
        q.m_oosegMag = 1.0f / length;
        q.m_interiorMaxT = q.m_groundMaxT = 1.0f;
        q.m_interiorT = q.m_groundT = length;
        q.m_interiorFace = q.m_groundFace = -1;
        q.m_faceIgnoreFlags = ignore;
        return q;
    }

    /// What one leaf through `fn` leaves behind.
    struct LinkRun
    {
        bool result = false;
        BspQuery_SegmentLink query{};
        Bytes faces;                  ///< the group's face records
        uint32_t tested = 0, hits = 0;
        int32_t overflow = 0;
        std::vector<uint16_t> listed; ///< the faces this call added to the tested list, in order
        bool operator==(const LinkRun& o) const
        {
            return result == o.result && std::memcmp(&query, &o.query, sizeof query) == 0 && faces == o.faces &&
                   tested == o.tested && hits == o.hits && listed == o.listed;
        }
    };

    /// One leaf of `group` through `fn` from the same start: its faces, the counters, an emptied digest cache (or none).
    LinkRun RunLink(LinkCacheFn fn, bool client, CMapObjGroup& group, const Bytes& faces, BspQuery_SegmentLink query,
                    uint32_t start, bool cache)
    {
        const uint32_t records = static_cast<uint32_t>(faces.size());
        std::memcpy(group.m_polyList, faces.data(), records);
        polyq::UseDigestCache(cache);
        Global<uint32_t>(off::BspQuery::testFaceSub) = start;
        Global<uint32_t>(off::BspQuery::hitFaceSub) = 77;
        g_linkOverflow = 0;
        LinkRun run;
        {
            bind::PolyScope scope(&group);
            run.result = fn(&query, nullptr, group.m_cAaBspNodePtr1, group.m_cAaBspNodePtr1.m_nodes);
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

    /// Each face listed carries the mark at `size` bytes a face; every other byte of the records as it was.
    bool MarkedAsListed(const Bytes& before, const LinkRun& run, uint32_t size)
    {
        Bytes expected = before;
        for (uint16_t f : run.listed)
            expected[static_cast<size_t>(f) * size] |= 0x80;
        return run.faces == expected;
    }

    void CleanroomSegmentLink()
    {
        polyq::UseNatives(false);   // Wow.exe's own at its address, its digests made by Wow.exe's GenerateDigest
        const LinkCacheFn client = reinterpret_cast<LinkCacheFn>(off::BspQuery_SegmentLink::GetFaceIndicesUsingCache);
        const LinkCacheFn ours = &native::BspQuery_SegmentLink_GetFaceIndicesUsingCache;

        static CMapObj root;
        static CMapObjGroup group;
        Bytes rootFile, groupFile;
        MakeClientBox(root, rootFile, group, groupFile);
        Check(group.m_cAaBspNodePtr1.m_nNodes == 1 && (group.m_cAaBspNodePtr1.m_nodes[0].m_flags & 4),
              "a client box group for the link queries: one BSP leaf");
        const Bytes fileFaces = Records(group, 24);

        // Face flags: the file's (F_RENDER), F_COLLISION alone, F_DETAIL alone, a mix with 0x02 and visited marks.
        std::vector<Bytes> flagSets;
        flagSets.push_back(fileFaces);
        for (uint8_t only : {uint8_t{0x08}, uint8_t{0x04}})
        {
            Bytes set = fileFaces;
            for (int f = 0; f < 12; ++f)
                set[2 * f] = only;
            flagSets.push_back(set);
        }
        Bytes mixed = fileFaces;
        const uint8_t mix[12] = {0x20, 0x08, 0x04, 0x00, 0x22, 0xA0, 0x28, 0x0C, 0x2A, 0x84, 0x20, 0x08};
        for (int f = 0; f < 12; ++f)
            mixed[2 * f] = mix[f], mixed[2 * f + 1] = static_cast<uint8_t>(f * 5);
        flagSets.push_back(mixed);

        struct Segment
        {
            C3Vector b, t;
        };
        const Segment segments[] = {
            {{-5, 0.25f, 0.5f}, {5, 0.25f, 0.5f}},     // through the box along x
            {{0.5f, -5, 0.25f}, {0.5f, 5, 0.25f}},     // along y
            {{0.25f, 0.5f, 5}, {0.25f, 0.5f, -5}},     // along -z
            {{-6, -1, -0.5f}, {6, 1.5f, 0.75f}},       // across
            {{10, 10, 10}, {12, 10, 10}},              // nowhere near
            {{0, 0.25f, 0.5f}, {5, 0.25f, 0.5f}},      // from inside: the faces behind at negative distances
            {{0, 0, 0}, {1, 0, 0}},                    // inside, its box reaching no face
        };

        bind::g_features.largeLeaves = false;
        bool same = true, overflowSame = true, found = false;
        auto compare = [&](const Bytes& faces, const Segment& s, uint32_t ignore, uint32_t start, bool cache) {
            const BspQuery_SegmentLink q = LinkQuery(group, s.b, s.t, ignore);
            const LinkRun a = RunLink(ours, false, group, faces, q, start, cache);
            const LinkRun b = RunLink(client, true, group, faces, q, start, cache);
            same = same && a == b;
            overflowSame = overflowSame && a.overflow == b.overflow;
            return a;
        };
        for (const Bytes& faces : flagSets)
            for (const Segment& s : segments)
                for (uint32_t ignore : {0x82u, 0x00u})
                    compare(faces, s, ignore, 0, true);
        const LinkRun alongX = compare(fileFaces, segments[0], 0x82, 0, true);
        found = alongX.result && alongX.query.m_interiorFace == 11 && alongX.query.m_groundFace == 11 &&
                alongX.listed.size() == 12;
        for (uint32_t start : {100u, 8191u, 8192u})
            compare(fileFaces, segments[0], 0x82, start, true);
        compare(fileFaces, segments[0], 0x82, 0, false);   // no digest cache
        Check(found, "the link query along x through ours: 12 faces tested, face 11 the nearest interior and ground face");
        Check(same, "GetFaceIndicesUsingCache over MOPY faces: Wow.exe's result, query, faces, counters and tested faces "
                    "(every flag mix, segment and start count, the cache off)");
        Check(overflowSame, "GetFaceIndicesUsingCache: the word behind m_overflowFlags as Wow.exe leaves it");

        // LargeLeaves (ours alone): past the client's 8,192 the faces still tested, up to 65,536.
        bind::g_features.largeLeaves = true;
        const BspQuery_SegmentLink q = LinkQuery(group, segments[0].b, segments[0].t, 0x82);
        const LinkRun past = RunLink(ours, false, group, fileFaces, q, 8192, true);
        const LinkRun last = RunLink(ours, false, group, fileFaces, q, 0x10000 - 6, true);
        const LinkRun full = RunLink(ours, false, group, fileFaces, q, 0x10000, true);
        Check(past.result && past.tested == 8192 + 12 && past.listed.size() == 12 && past.query.m_interiorFace == 11 &&
                  MarkedAsListed(fileFaces, past, 2) && past.hits == 77,
              "GetFaceIndicesUsingCache with LargeLeaves: 12 faces tested past the client's 8,192");
        Check(last.result && last.tested == 0x10000 && last.listed.size() == 6 && MarkedAsListed(fileFaces, last, 2) &&
                  full.result && full.tested == 0x10000 && full.listed.empty() && full.faces == fileFaces,
              "GetFaceIndicesUsingCache with LargeLeaves: testing stops at 65,536, the faces past it left unmarked");

        // MPY2 (ours alone, the natives' digests): marks at 4 bytes a face, the file's faces found.
        polyq::UseNatives(true);
        static CMapObj wideRoot;
        static CMapObjGroup wideGroup;
        Bytes wideRootFile, wideGroupFile;
        MakeWideBox(wideRoot, wideRootFile, wideGroup, wideGroupFile);
        const Bytes wideFaces = Records(wideGroup, 48);
        const BspQuery_SegmentLink wideQuery = LinkQuery(wideGroup, segments[0].b, segments[0].t, 0x82);
        const LinkRun wide = RunLink(ours, false, wideGroup, wideFaces, wideQuery, 0, true);
        const bool both = std::find(wide.listed.begin(), wide.listed.end(), 7) != wide.listed.end() &&
                          std::find(wide.listed.begin(), wide.listed.end(), 11) != wide.listed.end();
        Check(wide.result && both && wide.tested == wide.listed.size() && MarkedAsListed(wideFaces, wide, 4) &&
                  wide.query.m_interiorFace == 11 && wide.query.m_groundFace == 11 &&
                  std::fabs(wide.query.m_interiorT - 3) < 1e-4f,
              "GetFaceIndicesUsingCache over MPY2 faces: marked at 4 bytes a face, face 11 found 3 along the segment");
        polyq::UseNatives(false);
        polyq::UseDigestCache(false);
        std::memcpy(group.m_polyList, fileFaces.data(), fileFaces.size());
        Global<uint32_t>(off::BspQuery::testFaceSub) = 0, Global<uint32_t>(off::BspQuery::hitFaceSub) = 0;
        bind::ReleaseRoot(&wideRoot);
    }
