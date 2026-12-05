// SPDX-License-Identifier: GPL-3.0-or-later
// The native test's BSP queries: MPY2 faces, a leaf past 8,192 faces, the query result reader corrected in place.
// Part of NativeStockTest.cpp: inside its anonymous namespace, after its helpers.

    /// A group with MPY2 faces: made, its faces read at 4 bytes by Wow.exe's own queries through the native face
    /// readers (with and without the digest cache), its ground types MOQG's, an unreachable group's batches not drawn.
    void WidePolys()
    {
        Bytes rootFile = MakeNewerRoot(1);
        static CMapObj root;
        std::memset(&root, 0, sizeof root);
        root.m_pWmoData = rootFile.data();
        root.m_wmoFileSize = static_cast<int32_t>(rootFile.size());
        std::strcpy(root.m_wmoName, "world\\wmo\\x\\wide.wmo");
        InitList(root);
        native::CMapObj_Load(&root, nullptr);
        native::CMapObj_CreateMaterials(&root, nullptr);
        Bytes groupFile = MakeBox(Layout::Wide);
        static CMapObjGroup group;
        std::memset(&group, 0, sizeof group);
        group.m_parent = &root;
        group.m_filePtr = groupFile.data();
        group.m_fileSize = static_cast<int32_t>(groupFile.size());
        root.m_mapObjGroupArray[0] = &group;
        root.m_isGroupLoaded = 1;
        const uint32_t made = bind::GetCounts().widePolyGroups;
        native::CMapObjGroup_Create(&group, nullptr);
        Check((group.m_unkLoadedFlag & 1) && group.m_polyListSize == 12 && bind::PolySize(&group) == wxl::formats::wmo::kWidePolySize &&
                  group.m_batchListCount == 2 && bind::GetCounts().widePolyGroups == made + 1,
              "a group with MPY2 faces: made, its 12 faces read at 4 bytes");

        polyq::UseNatives(true);
        bool rays = true, boxes = true;
        for (bool cache : {false, true})
        {
            polyq::UseDigestCache(cache);
            std::vector<polyq::Hit> hits;
            rays = rays && polyq::AxisRays(&root, 0, hits) &&
                   std::all_of(hits.begin(), hits.end(), [](const polyq::Hit& h) { return h.hit && h.face >= 0 && h.face < 12; });
            std::vector<uint16_t> faces;
            // A box past the group's own (the cached test takes a vertex on a box face as outside, as Wow.exe does).
            const CAaBox around{{-3, -3, -3}, {3, 3, 3}};
            boxes = boxes && polyq::BoxTris(&group, around, faces) && faces.size() == 12 && faces.front() == 0 &&
                    faces.back() == 11;
        }
        // The visited marks taken back at 4 bytes: every face's flags as the file has them.
        bool marks = true;
        for (uint32_t i = 0; i < 12; ++i)
            marks = marks && bind::FaceFlags(group.m_polyList, i, 4) == (i == 9 ? 0x08 : 0x20);
        polyq::UseDigestCache(false);
        polyq::UseNatives(false);
        Check(rays && boxes && marks,
              "Wow.exe's ray and box queries over MPY2 faces through the native readers: every face found, the marks taken back");

        static CMapObjDef def;
        std::memset(&def, 0, sizeof def);
        def.m_owner = &root;
        const int32_t g0 = native::CMapObjDef_GetGroundType(&def, nullptr, 0, 0);
        const int32_t g9 = native::CMapObjDef_GetGroundType(&def, nullptr, 0, 9);
        const int32_t g10 = native::CMapObjDef_GetGroundType(&def, nullptr, 0, 10);
        const int32_t g11 = native::CMapObjDef_GetGroundType(&def, nullptr, 0, 11);
        Check(g0 == static_cast<int32_t>(root.m_materialList[1].m_groundType) && g9 == -1 && g10 == 77 && g11 == 88,
              "GetGroundType over MPY2 faces: MOQG's where the face carries one, else its material's, none for none");

        // Unreachable (0x80): built, its batches not drawn.
        Bytes hidden = MakeBox(Layout::Wide, 0x80);
        static CMapObjGroup unreachable;
        std::memset(&unreachable, 0, sizeof unreachable);
        unreachable.m_parent = &root;
        unreachable.m_filePtr = hidden.data();
        unreachable.m_fileSize = static_cast<int32_t>(hidden.size());
        root.m_mapObjGroupArray[0] = &unreachable;
        native::CMapObjGroup_Create(&unreachable, nullptr);
        Check((unreachable.m_unkLoadedFlag & 1) && unreachable.m_batchListCount == 0 && unreachable.m_polyListSize == 12 &&
                  unreachable.m_cAaBspNodePtr1.m_nNodes == 1,
              "an unreachable group (0x80): built with its faces and BSP, its batches not drawn");
        bind::ReleaseRoot(&root);
    }

    template <class T>
    T& Global(uintptr_t at) { return *reinterpret_cast<T*>(at); }

    /// A flat grid group of `side` x `side` cells (2 faces each) in one BSP leaf, the client's own layout.
    Bytes MakeGrid(uint32_t side)
    {
        const uint32_t n = side + 1, faces = 2 * side * side;
        Bytes movt(12 * n * n), monr(12 * n * n, 0), motv(8 * n * n, 0), movi(6 * faces), mopy(2 * faces, 0), mobr(2 * faces);
        for (uint32_t y = 0; y < n; ++y)
            for (uint32_t x = 0; x < n; ++x)
            {
                const float v[3] = {static_cast<float>(x), static_cast<float>(y), 0.0f};
                std::memcpy(&movt[12 * (y * n + x)], v, 12);
            }
        for (uint32_t c = 0, f = 0; c < side * side; ++c)
        {
            const uint16_t x = static_cast<uint16_t>(c % side), y = static_cast<uint16_t>(c / side);
            const uint16_t a = static_cast<uint16_t>(y * n + x), b = static_cast<uint16_t>(a + 1), d = static_cast<uint16_t>(a + n),
                           e = static_cast<uint16_t>(d + 1);
            const uint16_t tri[6] = {a, b, e, a, e, d};
            std::memcpy(&movi[12 * c], tri, 12);
            mopy[2 * f++] = 0x20, mopy[2 * f++] = 0x20;
        }
        for (uint32_t f = 0; f < faces; ++f)
        {
            const uint16_t i = static_cast<uint16_t>(f);
            std::memcpy(&mobr[2 * f], &i, 2);
        }
        Bytes node(16, 0);
        node[0] = 4;
        const int16_t none = -1;
        std::memcpy(&node[2], &none, 2), std::memcpy(&node[4], &none, 2);
        const uint16_t count = static_cast<uint16_t>(faces);
        std::memcpy(&node[6], &count, 2);
        Bytes moba(24, 0);
        const uint32_t start = 0;
        const uint16_t indexCount = static_cast<uint16_t>(std::min<uint32_t>(3 * faces, 0xFFFF)), hi = static_cast<uint16_t>(n * n - 1);
        std::memcpy(&moba[0x0C], &start, 4), std::memcpy(&moba[0x10], &indexCount, 2), std::memcpy(&moba[0x14], &hi, 2);
        Bytes mogp(0x44, 0);
        const uint32_t flags = 0x1;
        std::memcpy(&mogp[8], &flags, 4);
        const float box[6] = {0, 0, -1, static_cast<float>(side), static_cast<float>(side), 1};
        std::memcpy(&mogp[0x0C], box, sizeof box);
        const uint16_t ext = 1;
        std::memcpy(&mogp[0x2C], &ext, 2);
        Bytes sub;
        Put(sub, "MOPY", mopy), Put(sub, "MOVI", movi), Put(sub, "MOVT", movt), Put(sub, "MONR", monr), Put(sub, "MOTV", motv);
        Put(sub, "MOBA", moba), Put(sub, "MOBN", node), Put(sub, "MOBR", mobr);
        mogp.insert(mogp.end(), sub.begin(), sub.end());
        Bytes f;
        Put(f, "MVER", {17, 0, 0, 0});
        Put(f, "MOGP", mogp);
        return f;
    }

    /// One query's hits through GetTrisFromQuery (Wow.exe's own or corrected in place), from the client's empty pools.
    struct Tris
    {
        uint32_t faces = 0, status = 0;
        std::vector<uint16_t> indices, faceIndices;
    };
    template <class F>
    Tris RunTris(F&& run)
    {
        Global<uint32_t>(off::World::TriData::statusFlags) = 0, Global<uint32_t>(off::World::TriData::nBatches) = 0;
        Global<uint32_t>(off::World::TriData::faceIndexCursor) = 0, Global<uint32_t>(off::World::TriData::indexCursor) = 0;
        Global<uint32_t>(off::World::TriData::matrixPoolCount) = 0;
        run();
        Tris t;
        t.status = Global<uint32_t>(off::World::TriData::statusFlags);
        if (Global<uint32_t>(off::World::TriData::nBatches))
        {
            const auto* b = reinterpret_cast<const World::TriData_Batch*>(off::World::TriData::batches);
            t.faces = b->m_faceCount;
            if (b->m_indices && b->m_faceIndices)
                t.indices.assign(b->m_indices, b->m_indices + b->m_indexCount), t.faceIndices.assign(b->m_faceIndices, b->m_faceIndices + b->m_faceCount);
        }
        return t;
    }

    /// A leaf past the client's 8,192 faces: every face tested and found with LargeLeaves, the client's cap without;
    /// the result read by GetTrisFromQuery corrected in place as Wow.exe's own within the client's 8,192 hits, and past
    /// them up to the pools.
    void LargeLeaf()
    {
        Bytes rootFile = MakeNewerRoot(1);
        static CMapObj root;
        std::memset(&root, 0, sizeof root);
        root.m_pWmoData = rootFile.data();
        root.m_wmoFileSize = static_cast<int32_t>(rootFile.size());
        std::strcpy(root.m_wmoName, "world\\wmo\\x\\leaf.wmo");
        InitList(root);
        native::CMapObj_Load(&root, nullptr);
        native::CMapObj_CreateMaterials(&root, nullptr);
        Bytes groupFile = MakeGrid(70);   // 9,800 faces, one leaf
        static CMapObjGroup group;
        std::memset(&group, 0, sizeof group);
        group.m_parent = &root;
        group.m_filePtr = groupFile.data();
        group.m_fileSize = static_cast<int32_t>(groupFile.size());
        root.m_mapObjGroupArray[0] = &group;
        root.m_isGroupLoaded = 1;
        native::CMapObjGroup_Create(&group, nullptr);
        Check((group.m_unkLoadedFlag & 1) && group.m_polyListSize == 9800, "a grid group: 9,800 faces in one leaf");

        polyq::UseNatives(true);
        // Rays down onto the last faces of the leaf (past the first 8,192 tested), and a box over all of it.
        auto lastRow = [&](bool large) {
            bind::g_features.largeLeaves = large;
            uint32_t hits = 0;
            for (uint32_t x = 0; x < 70; ++x)
            {
                polyq::Hit h;
                polyq::Ray(&root, 0, {x + 0.25f, 69.75f, 1.0f}, {x + 0.25f, 69.75f, -1.0f}, h);
                hits += h.hit && h.face >= 8192;
            }
            return hits;
        };
        auto box = [&](bool large) {
            bind::g_features.largeLeaves = large;
            std::vector<uint16_t> faces;
            polyq::BoxTris(&group, {{-1, -1, -2}, {71, 71, 2}}, faces);
            return faces.size();
        };
        const uint32_t raysLarge = lastRow(true), raysClient = lastRow(false);
        const size_t boxLarge = box(true), boxClient = box(false);
        Check(raysLarge == 70 && raysClient == 0, "rays onto a leaf's faces past 8,192: found with LargeLeaves (70 of 70), "
                                                  "not by the client's cap");
        Check(boxLarge == 9800 && boxClient == 8192, "a box over the leaf: its 9,800 faces with LargeLeaves, the client's 8,192 without");

        // GetTrisFromQuery over 100 hits: Wow.exe's own and corrected in place give the same batch; over 9,800: Wow.exe's
        // none, corrected all of them (the pools hold 16,384 faces), none with LargeLeaves off (its limit written again).
        static CMapObjDef def;
        std::memset(&def, 0, sizeof def);
        def.m_owner = &root;
        auto hitsOf = [&](uint32_t count) {
            for (uint32_t i = 0; i < count; ++i)
                bind::RecordHit(i, static_cast<uint16_t>(i));
            Global<uint32_t>(off::BspQuery::hitFaceSub) = count;
            Global<uint32_t>(off::BspQuery::testFaceSub) = 0;
        };
        using TrisFn = void(__fastcall*)(CMapObjGroup*, void*, void*, void*, void*, uint32_t);
        const auto client = [&] { reinterpret_cast<TrisFn>(off::CMapObjGroup::GetTrisFromQuery)(&group, nullptr, nullptr, nullptr, &def, 0); };
        const auto corrected = [&] {
            const test::Patched patched(patch::QueryResultSites(bind::HitLimit()));
            if (patched)
                client();
        };
        wxl::stock::Unstub(off::CMapObjGroup::GetTrisFromQuery);
        bind::g_features.largeLeaves = true;
        hitsOf(100);
        const Tris few = RunTris(client);
        const Tris fewCorrected = RunTris(corrected);
        hitsOf(9800);
        const Tris many = RunTris(client);
        const Tris manyCorrected = RunTris(corrected);
        bind::g_features.largeLeaves = false;
        const Tris manyOff = RunTris(corrected);
        bind::g_features.largeLeaves = true;
        polyq::RecordBoxQueries();
        Check(few.faces == 100 && few.indices == fewCorrected.indices && few.faceIndices == fewCorrected.faceIndices &&
                  few.status == fewCorrected.status,
              "GetTrisFromQuery corrected in place: its batch is Wow.exe's own within the client's 8,192 hits");
        Check(many.faces == 0 && manyCorrected.faces == 9800 && manyCorrected.faceIndices.size() == 9800 &&
                  manyCorrected.faceIndices[9799] == 9799 && manyOff.faces == 0 && manyOff.status == many.status,
              "past 8,192 hits: Wow.exe's own none, corrected all 9,800 from our arrays (none with LargeLeaves off)");
        polyq::UseNatives(false);
        bind::ReleaseRoot(&root);
    }
