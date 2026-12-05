// SPDX-License-Identifier: GPL-3.0-or-later
// The native test's volume query face readers beside Wow.exe's own, called by address on the same inputs:
// BspQuery_Volume<CAaBox>::operator() and GetFaceIndicesUsingCache, BspQuery_Volume<CWFrustum>::operator(); then the
// cases where ours means to differ (MPY2 faces, LargeLeaves), checked against the expected result alone.
// Part of NativeStockTest.cpp: inside its anonymous namespace, after CleanroomSegmentTest.inl (MakeClientBox,
// MakeWideBox, Records, ClientTestFaces, ClientHitFaces, LinkFlagSets).

    // ---- BspQuery_Volume<CAaBox> and BspQuery_Volume<CWFrustum> ----

    template <class Query>
    using VolumeFaceFn = void(__fastcall*)(Query*, void*, uint16_t);
    template <class Query>
    using VolumeLeafFn = bool(__fastcall*)(Query*, void*, const CAaBsp&, const CAaBspNode*);

    /// The readers one run goes through: the leaf reader first when there is one, the face reader for each face of the
    /// leaf when there is no leaf reader or it gives false (as the client's BSP walk does).
    template <class Query>
    struct VolumeReaders
    {
        VolumeFaceFn<Query> face = nullptr;
        VolumeLeafFn<Query> leaf = nullptr;
    };

    int32_t g_volumeOverflow = 0;   ///< the word a volume query's m_overflowFlags points at

    /// A volume query over a group as the client starts one, the overflow word given or not.
    template <class Query, class Volume>
    Query VolumeQuery(const CMapObjGroup& group, const Volume* volume, uint16_t ignore, bool overflowWord)
    {
        Query q;
        std::memset(&q, 0, sizeof q);
        q.m_overflowFlags = overflowWord ? &g_volumeOverflow : nullptr;
        q.m_faces = group.m_polyList, q.m_vertexList = group.m_vertexList, q.m_indices = group.m_indices;
        q.m_volume = volume;
        q.m_faceIgnoreFlags = ignore;
        return q;
    }

    /// What one leaf through the volume readers leaves behind.
    struct VolumeRun
    {
        bool result = false;
        Bytes query;                  ///< the query's bytes
        Bytes faces;                  ///< the group's face records
        uint32_t tested = 0, hits = 0;
        int32_t overflow = 0;
        bool clientListKept = true;   ///< Wow.exe's tested list as it was (checked for ours)
        bool hitsMirrored = true;     ///< our hits below 8,192 also in Wow.exe's array (checked for ours)
        std::vector<uint16_t> listed; ///< the faces this run added to the tested list, in order
        std::vector<uint16_t> added;  ///< the faces this run added to the hits, in order
        bool operator==(const VolumeRun& o) const
        {
            return result == o.result && query == o.query && faces == o.faces && tested == o.tested && hits == o.hits &&
                   overflow == o.overflow && listed == o.listed && added == o.added;
        }
    };

    /// One leaf of `group` through `readers` from the same start (`start` faces tested, `hitStart` hit), an emptied
    /// digest cache or none for a leaf reader: its faces, the counters, the faces listed and hit.
    template <class Query>
    VolumeRun RunVolume(const VolumeReaders<Query>& readers, bool client, CMapObjGroup& group, const Bytes& faces, Query query,
                        uint32_t start, uint32_t hitStart, bool cache)
    {
        constexpr uint16_t kUnset = 0xBEEF;
        const uint32_t records = static_cast<uint32_t>(faces.size());
        std::memcpy(group.m_polyList, faces.data(), records);
        if (readers.leaf)
            polyq::UseDigestCache(cache);
        Global<uint32_t>(off::BspQuery::testFaceSub) = start;
        Global<uint32_t>(off::BspQuery::hitFaceSub) = hitStart;
        const uint32_t testEnd = std::min<uint32_t>(start + 16, bind::kClientQueryFaces);
        const uint32_t hitEnd = std::min<uint32_t>(hitStart + 16, bind::kClientQueryFaces);
        std::fill(ClientTestFaces() + std::min(start, testEnd), ClientTestFaces() + testEnd, kUnset);
        std::fill(ClientHitFaces() + std::min(hitStart, hitEnd), ClientHitFaces() + hitEnd, kUnset);
        std::fill(bind::g_hitFaces + std::min(hitStart, bind::kQueryFaces),
                  bind::g_hitFaces + std::min<uint32_t>(hitStart + 16, bind::kQueryFaces), kUnset);
        g_volumeOverflow = 0;
        VolumeRun run;
        {
            bind::PolyScope scope(&group);
            const CAaBsp& bsp = group.m_cAaBspNodePtr1;
            const CAaBspNode* leaf = bsp.m_nodes;
            if (readers.leaf)
                run.result = readers.leaf(&query, nullptr, bsp, leaf);
            if (!run.result && readers.face)
                for (uint32_t i = 0; i < leaf->m_nFaces; ++i)
                    readers.face(&query, nullptr, bsp.m_nodeFaceIndices[leaf->m_faceStart + i]);
        }
        const auto* q = reinterpret_cast<const uint8_t*>(&query);
        run.query.assign(q, q + sizeof query);
        run.faces = Records(group, records);
        run.tested = Global<uint32_t>(off::BspQuery::testFaceSub);
        run.hits = Global<uint32_t>(off::BspQuery::hitFaceSub);
        run.overflow = g_volumeOverflow;
        const uint16_t* testList = client ? ClientTestFaces() : bind::g_testFaces;
        const uint16_t* hitList = client ? ClientHitFaces() : bind::g_hitFaces;
        const uint32_t room = client ? bind::kClientQueryFaces : bind::kQueryFaces;
        for (uint32_t i = start; i < run.tested && i < room; ++i)
            run.listed.push_back(testList[i]);
        for (uint32_t i = hitStart; i < run.hits && i < room; ++i)
            run.added.push_back(hitList[i]);
        if (!client)
        {
            run.clientListKept = std::all_of(ClientTestFaces() + std::min(start, testEnd), ClientTestFaces() + testEnd,
                                             [](uint16_t f) { return f == kUnset; });
            for (uint32_t i = hitStart; i < run.hits && i < bind::kClientQueryFaces; ++i)
                run.hitsMirrored = run.hitsMirrored && ClientHitFaces()[i] == bind::g_hitFaces[i];
        }
        return run;
    }

    /// Ours and Wow.exe's over the same leaf from the same start: `same` cleared when they differ, `kept` when ours wrote
    /// Wow.exe's tested list or left a hit below 8,192 out of Wow.exe's array. Ours returned.
    struct VolumeTally
    {
        bool same = true;
        bool kept = true;
    };
    template <class Query>
    VolumeRun CompareVolume(const VolumeReaders<Query>& ours, const VolumeReaders<Query>& client, CMapObjGroup& group,
                            const Bytes& faces, const Query& query, uint32_t start, bool cache, VolumeTally& tally)
    {
        const VolumeRun a = RunVolume(ours, false, group, faces, query, start, 77, cache);
        const VolumeRun b = RunVolume(client, true, group, faces, query, start, 77, cache);
        tally.same = tally.same && a == b;
        tally.kept = tally.kept && a.clientListKept && a.hitsMirrored;
        return a;
    }

    /// Each face listed carries the mark at `size` bytes a face; every other byte of the records as it was.
    bool VolumeMarked(const Bytes& before, const VolumeRun& run, uint32_t size)
    {
        Bytes expected = before;
        for (uint16_t f : run.listed)
            expected[static_cast<size_t>(f) * size] |= 0x80;
        return run.faces == expected;
    }

    std::vector<uint16_t> Sorted(std::vector<uint16_t> faces)
    {
        std::sort(faces.begin(), faces.end());
        return faces;
    }

    /// The boxes the volume queries are given, around the 4 x 4 x 4 box group.
    std::vector<CAaBox> TestBoxes()
    {
        const float nan = std::nanf("");
        return {
            {{-3, -3, -3}, {3, 3, 3}},     // around the whole group
            {{-1, -1, -1}, {1, 1, 1}},     // inside, touching no face
            {{-2, -2, -2}, {2, 2, 2}},     // the group's own box: every vertex on it
            {{0, -3, -3}, {3, 3, 3}},      // the half at x >= 0
            {{3, 3, 3}, {-3, -3, -3}},     // inverted on every axis
            {{1, -3, -3}, {-1, 3, 3}},     // inverted on x alone
            {{nan, -1, -1}, {1, 1, 1}},    // {-1..1}, b.x NaN
            {{-3, -3, -3}, {3, nan, 3}},   // {-3..3}, t.y NaN
        };
    }
    constexpr uint16_t kVolumeIgnores[] = {0x80, 0xA0, 0x180, 0x280};
    constexpr uint32_t kVolumeStarts[] = {8185, 8191, 8192};

    /// Ours alone with LargeLeaves over the file's faces (no face ignored but the visited ones, 2 bytes a face): from
    /// 8,192 faces tested (8,190 hit) the leaf read as from none; 6 faces short of 65,536 the first 6 tested, the overflow
    /// bit set; at 65,536 nothing tested, the overflow bit set.
    template <class Query>
    bool LargeLeavesHold(const VolumeReaders<Query>& ours, CMapObjGroup& group, const Bytes& faces, const Query& query)
    {
        bind::g_features.largeLeaves = false;
        const VolumeRun base = RunVolume(ours, false, group, faces, query, 0, 77, true);
        bind::g_features.largeLeaves = true;
        const VolumeRun past = RunVolume(ours, false, group, faces, query, 8192, 8190, true);
        const VolumeRun last = RunVolume(ours, false, group, faces, query, 0x10000 - 6, 77, true);
        const VolumeRun full = RunVolume(ours, false, group, faces, query, 0x10000, 77, true);
        bind::g_features.largeLeaves = false;
        if (base.listed.size() != 12)
            return false;
        const std::vector<uint16_t> firstSix(base.listed.begin(), base.listed.begin() + 6);
        std::vector<uint16_t> hitsOfSix;
        for (uint16_t f : base.added)
            if (std::find(firstSix.begin(), firstSix.end(), f) != firstSix.end())
                hitsOfSix.push_back(f);
        return past.tested == 8192 + 12 && past.listed == base.listed && past.added == base.added && past.overflow == 0 &&
               past.hitsMirrored && past.hits == 8190 + base.added.size() && VolumeMarked(faces, past, 2) &&
               last.tested == 0x10000 && last.listed == firstSix && last.added == hitsOfSix && last.overflow == 1 &&
               VolumeMarked(faces, last, 2) && full.tested == 0x10000 && full.listed.empty() && full.added.empty() &&
               full.overflow == 1 && full.faces == faces;
    }

    void CleanroomVolumeBox()
    {
        polyq::UseNatives(false);   // Wow.exe's own at its address, its digests made by Wow.exe's GenerateDigest
        const bool savedLarge = bind::g_features.largeLeaves;
        using Query = BspQuery_Volume_CAaBox;
        const auto clientFaceFn = reinterpret_cast<VolumeFaceFn<Query>>(off::BspQuery_Volume_CAaBox::operator_call);
        const auto clientLeafFn = reinterpret_cast<VolumeLeafFn<Query>>(off::BspQuery_Volume_CAaBox::GetFaceIndicesUsingCache);
        const VolumeReaders<Query> ourFace{&native::BspQuery_Volume_operator_007C9B10, nullptr};
        const VolumeReaders<Query> clientFace{clientFaceFn, nullptr};
        const VolumeReaders<Query> ourLeaf{nullptr, &native::BspQuery_Volume_GetFaceIndicesUsingCache};
        const VolumeReaders<Query> clientLeaf{nullptr, clientLeafFn};

        static CMapObj root;
        static CMapObjGroup group;
        Bytes rootFile, groupFile;
        MakeClientBox(root, rootFile, group, groupFile);
        const Bytes fileFaces = Records(group, 24);
        std::vector<Bytes> flagSets = LinkFlagSets(fileFaces, {0, 1, 2, 0xFF});
        flagSets.push_back(fileFaces);
        const std::vector<CAaBox> boxes = TestBoxes();

        bind::g_features.largeLeaves = false;
        VolumeTally tally;
        bool faceFound = true, leafFound = true, limits = true;
        for (bool leaf : {false, true})
        {
            const VolumeReaders<Query>& ours = leaf ? ourLeaf : ourFace;
            const VolumeReaders<Query>& client = leaf ? clientLeaf : clientFace;
            auto compare = [&](const Bytes& faces, const CAaBox& box, uint16_t ignore, uint32_t start, bool word) {
                const Query query = VolumeQuery<Query>(group, &box, ignore, word);
                return CompareVolume(ours, client, group, faces, query, start, true, tally);
            };
            for (const Bytes& faces : flagSets)
                for (const CAaBox& box : boxes)
                    for (uint16_t ignore : kVolumeIgnores)
                        compare(faces, box, ignore, 0, true);
            // The test limit: faces already tested, the overflow word given or not; a face left alone sets no bit.
            for (const Bytes& faces : flagSets)
                for (uint32_t start : kVolumeStarts)
                    for (bool word : {true, false})
                        compare(faces, boxes[0], 0x80, start, word);

            const VolumeRun all = compare(fileFaces, boxes[0], 0x80, 0, true);
            const VolumeRun none = compare(fileFaces, boxes[1], 0x80, 0, true);
            const VolumeRun ignored = compare(fileFaces, boxes[0], 0xA0, 0, true);
            const VolumeRun short7 = compare(fileFaces, boxes[0], 0x80, 8185, true);
            const VolumeRun short1 = compare(fileFaces, boxes[0], 0x80, 8191, true);
            const VolumeRun full = compare(fileFaces, boxes[0], 0x80, 8192, true);
            const VolumeRun fullNoWord = compare(fileFaces, boxes[0], 0x80, 8192, false);
            const bool common = all.result == leaf && all.listed.size() == 12 && Sorted(all.added) == Sorted(all.listed) &&
                                all.hits == 77 + 12 && VolumeMarked(fileFaces, all, 2) && none.listed.size() == 12 &&
                                none.added.empty() && ignored.listed.empty() && ignored.faces == fileFaces;
            limits = limits && short7.tested == 8192 && short7.listed.size() == 7 && short7.overflow == 1 &&
                     short1.listed.size() == 1 && short1.overflow == 1 && full.listed.empty() && full.overflow == 1 &&
                     full.faces == fileFaces && fullNoWord.listed.empty() && fullNoWord.overflow == 0;
            if (!leaf)
                faceFound = common;
            else
            {
                // The digest's sides: a vertex on the box is outside it, a NaN bound puts no vertex on its side.
                const VolumeRun onBox = compare(fileFaces, boxes[2], 0x80, 0, true);
                const VolumeRun invertedX = compare(fileFaces, boxes[5], 0x80, 0, true);
                const VolumeRun nanLow = compare(fileFaces, boxes[6], 0x80, 0, true);
                leafFound = common && onBox.listed.size() == 12 && onBox.added.empty() &&
                            Sorted(invertedX.added) == std::vector<uint16_t>{0, 1, 2, 3, 4, 5, 8, 9} &&
                            Sorted(nanLow.added) == std::vector<uint16_t>{10, 11};
            }
        }
        // No digest cache: false, nothing written; through the face reader after it, the face by face result.
        const VolumeRun noCache = CompareVolume(ourLeaf, clientLeaf, group, fileFaces,
                                                VolumeQuery<Query>(group, &boxes[0], 0x80, true), 0, false, tally);
        const VolumeReaders<Query> ourWalk{ourFace.face, ourLeaf.leaf};
        const VolumeReaders<Query> clientWalk{clientFace.face, clientLeaf.leaf};
        const VolumeRun walk = CompareVolume(ourWalk, clientWalk, group, fileFaces,
                                             VolumeQuery<Query>(group, &boxes[0], 0x80, true), 0, false, tally);
        Check(faceFound, "Volume<CAaBox>::operator() through ours: {-3..3} hits the 12 faces, {-1..1} none, 0xA0 ignores all");
        Check(leafFound, "Volume<CAaBox>::GetFaceIndicesUsingCache through ours: {-3..3} hits the 12 faces; on the box, "
                         "{-1..1} none; inverted on x 8 faces; b.x NaN faces 10 and 11");
        Check(limits, "the box readers at the client's limit: the faces up to 8,192 tested, the overflow bit set when given");
        Check(!noCache.result && noCache.tested == 0 && noCache.hits == 77 && noCache.faces == fileFaces &&
                  walk.listed.size() == 12 && walk.added.size() == 12,
              "Volume<CAaBox>::GetFaceIndicesUsingCache without a digest cache: false, nothing written");
        Check(tally.same, "Volume<CAaBox>::operator() and GetFaceIndicesUsingCache over MOPY faces: Wow.exe's result, query, "
                          "faces, counters, overflow word, tested and hit faces (every flag set, box, ignore and start count)");
        Check(tally.kept, "the box readers: Wow.exe's tested list never written by ours, our hits mirrored into Wow.exe's");

        // LargeLeaves (ours alone): past the client's 8,192 the faces still tested; at 65,536 the overflow bit.
        const Query wholeBox = VolumeQuery<Query>(group, &boxes[0], 0x80, true);
        Check(LargeLeavesHold(ourFace, group, fileFaces, wholeBox) && LargeLeavesHold(ourLeaf, group, fileFaces, wholeBox),
              "the box readers with LargeLeaves: 12 faces tested past 8,192, hits past 8,192 in ours alone, the overflow bit "
              "at 65,536");

        // MPY2 (ours alone, the natives' digests): marks at 4 bytes a face, the high flag bits (0x100 of faces 10 and 11)
        // and the materials never read.
        polyq::UseNatives(true);
        static CMapObj wideRoot;
        static CMapObjGroup wideGroup;
        Bytes wideRootFile, wideGroupFile;
        MakeWideBox(wideRoot, wideRootFile, wideGroup, wideGroupFile);
        const Bytes wideFaces = Records(wideGroup, 48);
        bool wide = true;
        for (const VolumeReaders<Query>* ours : {&ourFace, &ourLeaf})
        {
            const VolumeRun all = RunVolume(*ours, false, wideGroup, wideFaces,
                                            VolumeQuery<Query>(wideGroup, &boxes[0], 0x180, true), 0, 77, true);
            const VolumeRun none = RunVolume(*ours, false, wideGroup, wideFaces,
                                             VolumeQuery<Query>(wideGroup, &boxes[1], 0x80, true), 0, 77, true);
            std::vector<uint16_t> every(12);
            for (uint16_t f = 0; f < 12; ++f)
                every[f] = f;
            wide = wide && Sorted(all.listed) == every && Sorted(all.added) == every && VolumeMarked(wideFaces, all, 4) &&
                   none.listed.size() == 12 && none.added.empty() && VolumeMarked(wideFaces, none, 4);
        }
        Check(wide, "the box readers over MPY2 faces: marked at 4 bytes a face, the high flag bits ignored, 12 faces hit");

        polyq::UseNatives(false);
        polyq::UseDigestCache(false);
        std::memcpy(group.m_polyList, fileFaces.data(), fileFaces.size());
        Global<uint32_t>(off::BspQuery::testFaceSub) = 0, Global<uint32_t>(off::BspQuery::hitFaceSub) = 0;
        bind::g_features.largeLeaves = savedLarge;
        bind::ReleaseRoot(&wideRoot);
    }

    float& Axis(C3Vector& v, int axis) { return axis == 0 ? v.x : axis == 1 ? v.y : v.z; }

    /// A frustum shaped as the box `box`: six planes n.p + d = 0 with axis normals, pointing into the box when `inward`
    /// and out of it otherwise (the client's sign convention is not given to these tests: both are compared); its
    /// eight corners x first, then y, then z; the view fields at zero.
    CWFrustum BoxFrustum(const CAaBox& box, bool inward)
    {
        CWFrustum f;
        std::memset(&f, 0, sizeof f);
        C3Vector lo = box.b, hi = box.t;
        const float s = inward ? 1.0f : -1.0f;
        for (int axis = 0; axis < 3; ++axis)
        {
            C4Plane& low = f.planes[2 * axis];
            C4Plane& high = f.planes[2 * axis + 1];
            Axis(low.n, axis) = s, low.d = -s * Axis(lo, axis);
            Axis(high.n, axis) = -s, high.d = s * Axis(hi, axis);
        }
        for (int i = 0; i < 8; ++i)
            f.corners[i] = {(i & 1) ? hi.x : lo.x, (i & 2) ? hi.y : lo.y, (i & 4) ? hi.z : lo.z};
        return f;
    }

    void CleanroomVolumeFrustum()
    {
        polyq::UseNatives(false);
        const bool savedLarge = bind::g_features.largeLeaves;
        using Query = BspQuery_Volume_CWFrustum;
        const VolumeReaders<Query> ours{&native::BspQuery_Volume_operator_007C7660, nullptr};
        const VolumeReaders<Query> client{reinterpret_cast<VolumeFaceFn<Query>>(off::BspQuery_Volume_CWFrustum::operator_call),
                                          nullptr};

        static CMapObj root;
        static CMapObjGroup group;
        Bytes rootFile, groupFile;
        MakeClientBox(root, rootFile, group, groupFile);
        const Bytes fileFaces = Records(group, 24);
        std::vector<Bytes> flagSets = LinkFlagSets(fileFaces, {0, 1, 2, 0xFF});
        flagSets.push_back(fileFaces);

        // The frusta: the first boxes of TestBoxes and one far from the group, each way; one plane distance NaN.
        const std::vector<CAaBox> boxes = TestBoxes();
        std::vector<CAaBox> shapes(boxes.begin(), boxes.begin() + 4);
        shapes.push_back({{5, 5, 5}, {9, 9, 9}});
        std::vector<CWFrustum> frusta;
        for (const CAaBox& box : shapes)
            for (bool inward : {true, false})
                frusta.push_back(BoxFrustum(box, inward));
        for (bool inward : {true, false})
        {
            frusta.push_back(BoxFrustum(shapes[0], inward));
            frusta.back().planes[0].d = std::nanf("");
        }

        bind::g_features.largeLeaves = false;
        VolumeTally tally;
        bool someHit = false, someMissed = false;
        auto compare = [&](const Bytes& faces, const CWFrustum& f, uint16_t ignore, uint32_t start, bool word) {
            return CompareVolume(ours, client, group, faces, VolumeQuery<Query>(group, &f, ignore, word), start, false, tally);
        };
        for (const Bytes& faces : flagSets)
            for (const CWFrustum& f : frusta)
                for (uint16_t ignore : kVolumeIgnores)
                {
                    const VolumeRun run = compare(faces, f, ignore, 0, true);
                    someHit = someHit || !run.added.empty();
                    someMissed = someMissed || (!run.listed.empty() && run.added.empty());
                }
        for (const Bytes& faces : flagSets)
            for (size_t i : {size_t{0}, size_t{1}})
                for (uint32_t start : kVolumeStarts)
                    for (bool word : {true, false})
                        compare(faces, frusta[i], 0x80, start, word);
        Check(someHit && someMissed, "Volume<CWFrustum>::operator(): the frusta made here give hits and misses");
        Check(tally.same, "Volume<CWFrustum>::operator() over MOPY faces: Wow.exe's query, faces, counters, overflow word, "
                          "tested and hit faces (every flag set, frustum, ignore and start count)");
        Check(tally.kept, "the frustum reader: Wow.exe's tested list never written by ours, our hits mirrored into Wow.exe's");

        // LargeLeaves (ours alone), both plane signs of the frustum around the group.
        Check(LargeLeavesHold(ours, group, fileFaces, VolumeQuery<Query>(group, &frusta[0], 0x80, true)) &&
                  LargeLeavesHold(ours, group, fileFaces, VolumeQuery<Query>(group, &frusta[1], 0x80, true)),
              "the frustum reader with LargeLeaves: 12 faces tested past 8,192, the overflow bit at 65,536");

        // MPY2 (ours alone): marks at 4 bytes a face, the high flag bits ignored, the same hits as over MOPY faces.
        polyq::UseNatives(true);
        static CMapObj wideRoot;
        static CMapObjGroup wideGroup;
        Bytes wideRootFile, wideGroupFile;
        MakeWideBox(wideRoot, wideRootFile, wideGroup, wideGroupFile);
        const Bytes wideFaces = Records(wideGroup, 48);
        bool wide = true;
        for (const CWFrustum& f : frusta)
        {
            const VolumeRun narrow = RunVolume(ours, false, group, fileFaces, VolumeQuery<Query>(group, &f, 0x180, true), 0, 77,
                                               false);
            const VolumeRun four = RunVolume(ours, false, wideGroup, wideFaces, VolumeQuery<Query>(wideGroup, &f, 0x180, true), 0,
                                             77, false);
            wide = wide && four.listed.size() == 12 && Sorted(four.added) == Sorted(narrow.added) &&
                   VolumeMarked(wideFaces, four, 4);
        }
        Check(wide, "the frustum reader over MPY2 faces: marked at 4 bytes a face, the high flag bits ignored, MOPY's hits");

        polyq::UseNatives(false);
        std::memcpy(group.m_polyList, fileFaces.data(), fileFaces.size());
        Global<uint32_t>(off::BspQuery::testFaceSub) = 0, Global<uint32_t>(off::BspQuery::hitFaceSub) = 0;
        bind::g_features.largeLeaves = savedLarge;
        bind::ReleaseRoot(&wideRoot);
    }
