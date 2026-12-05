// SPDX-License-Identifier: GPL-3.0-or-later
// The native test's CMap::PrepareMapObjDefs beside Wow.exe's own with LodBases off, on the same placements reset before
// each run: every call the walk makes (with its arguments) in order, and the memory it writes (the distances of the
// root and its groups, unused_0190, the flags). Cases: addToScene off, 1 and 0x100; placements unprepared inside and
// outside the object area; a disabled placement; a group with two occluders; groups not loaded with and without a read
// under way; waits inside and outside the group area; a box touching the area's face; NaN in a box, in the area, in
// the player's position and in the root's distance. Then the case where ours means to differ (LodInteriorDoodads: a far
// interior group's doodads wait), alone. Part of NativeStockTest.cpp: inside its anonymous namespace, after
// NativeLodBases.inl (its list helpers).

    // The walk's calls: a kind, then its arguments as pointers, indices and float bits.
    std::vector<std::vector<uintptr_t>> g_prep;
    uintptr_t Addr(const void* p) { return reinterpret_cast<uintptr_t>(p); }

    /// The placements the walk reads: one root of three groups (0 loaded with two occluders, 1 not loaded, 2 being
    /// read); placement 0 prepared with three def groups, 1 unprepared inside the object area (its two def groups
    /// linked by PrepareMapObjDef), 2 unprepared far outside it.
    struct PrepWorld
    {
        static constexpr uint32_t kGroups = 3, kDefs = 3;
        CMapObj root;
        SMOGroupInfo info[kGroups];
        CMapObjGroup groups[kGroups];
        CMapObjOccluder occluders[2];
        CMapObjDef defs[kDefs];
        CMapObjDefGroup defGroups[kDefs][kGroups];
        CMapBaseObjLink links[kDefs][kGroups];
        uint32_t groupCount[kDefs];
        CAsyncObject async;   ///< group 2's read under way
    };
    PrepWorld g_pw;

    void PrepLinkGroups(uint32_t d)
    {
        for (uint32_t i = 0; i < g_pw.groupCount[d]; ++i)
            kLinkToTail(&g_pw.defs[d].m_mapObjDefGroupLinkList, nullptr, &g_pw.links[d][i]);
    }

    void AddFlag(CMapBaseObj& object, uint32_t flag) { object.m_flags = static_cast<MapObjFlag>(object.m_flags | flag); }

    void __fastcall PrepReadGroup(CMapObj* root, void*, uint32_t index) { g_prep.push_back({1, Addr(root), index}); }
    void __fastcall PrepReadGroupFull(CMapObj* root, void*, uint32_t index, uint32_t preLoad)
    {
        g_prep.push_back({2, Addr(root), index, preLoad});
    }
    // The waits leave what they wait for loaded (the walk reads it again after them).
    void __fastcall PrepWaitLoad(CMapObj* root, void*)
    {
        g_prep.push_back({3, Addr(root)});
        root->m_isGroupLoaded = 1;
    }
    void __fastcall PrepWaitLoadGroup(CMapObj* root, void*, uint32_t index)
    {
        g_prep.push_back({4, Addr(root), index});
        root->m_mapObjGroupArray[index]->m_unkLoadedFlag |= 1;
    }
    void __cdecl PrepPrepareDef(CMapObjDef* def, CMapObj* root)
    {
        g_prep.push_back({5, Addr(def), Addr(root)});
        AddFlag(*def, MAPOBJ_FLAG_PREPARED);
        for (uint32_t d = 0; d < PrepWorld::kDefs; ++d)
            if (def == &g_pw.defs[d])
                PrepLinkGroups(d);
    }
    void __cdecl PrepInit(CMapObj* root, CMapObjGroup* group, CMapObjDef* def, CMapObjDefGroup* defGroup)
    {
        g_prep.push_back({6, Addr(root), Addr(group), Addr(def), Addr(defGroup)});
        AddFlag(*defGroup, MAPOBJ_FLAG_GROUP_INIT);
    }
    void __cdecl PrepRefs(CMapObj* root, CMapObjGroup* group, CMapObjDef* def, CMapObjDefGroup* defGroup)
    {
        g_prep.push_back({7, Addr(root), Addr(group), Addr(def), Addr(defGroup)});
        AddFlag(*defGroup, MAPOBJ_FLAG_REFS_CREATED);
    }
    void __cdecl PrepFreeLinks(const CAaBox* box) { g_prep.push_back({8, Addr(box)}); }
    void __fastcall PrepBarrierGroup(void* barrier, void*, CMapObjDefGroup* defGroup, float margin)
    {
        g_prep.push_back({9, Addr(barrier), Addr(defGroup), Bits(margin)});
    }
    void __fastcall PrepBarrier(void* barrier, void*, const CAaBox* box, float margin)
    {
        g_prep.push_back({10, Addr(barrier), Addr(box), Bits(margin)});
    }
    void __cdecl PrepAdd(CMapObjDef* def, CMapObjDefGroup* defGroup) { g_prep.push_back({11, Addr(def), Addr(defGroup)}); }
    void __cdecl PrepOccluder(const C3Vector* a, const C3Vector* b)
    {
        g_prep.push_back({12, Bits(a->x), Bits(a->y), Bits(a->z), Bits(b->x), Bits(b->y), Bits(b->z)});
    }

    size_t PrepCount(uintptr_t kind)
    {
        return static_cast<size_t>(std::count_if(g_prep.begin(), g_prep.end(), [&](const auto& c) { return c[0] == kind; }));
    }

    /// One run's settings: the walk's argument, the client's globals, and a change made to the placements.
    struct PrepCase
    {
        const char* what = "";
        uint32_t addToScene = 1;
        int32_t preload = 1, streaming = 0, rootLoaded = 1;
        bool disabled = false;
        CAaBox objectArea{{-5000, -5000, -5000}, {5000, 5000, 5000}};
        CAaBox groupArea{{0, -150, -150}, {30, 150, 150}};
        C3Vector player{1, 2, 3};
        float rootDistance = 1.0e30f;
        void (*change)(PrepWorld&) = nullptr;
    };

    CAaBox Around(float x, float half) { return {{x - half, -half, -half}, {x + half, half, half}}; }

    void PrepReset(const PrepCase& c)
    {
        PrepWorld& w = g_pw;
        std::memset(&w, 0, sizeof w);
        w.root.m_isGroupLoaded = c.rootLoaded;
        w.root.m_groupInfo = w.info, w.root.m_groupInfoCount = PrepWorld::kGroups;
        w.root.m_distToCamera = c.rootDistance;
        for (uint32_t g = 0; g < PrepWorld::kGroups; ++g) {
            w.info[g].m_flags = 0x8;
            CMapObjGroup& group = w.groups[g];
            group.m_distToCamera = 1.0e30f, group.unused_0190 = 7.0f;
            Empty(group.m_occluderList, offsetof(CMapObjOccluder, m_link));
            w.root.m_mapObjGroupArray[g] = &group;
        }
        w.groups[0].m_unkLoadedFlag = 1;
        w.groups[2].m_asyncObjPtr = &w.async;
        w.occluders[0].m_start = {1, 2, 3}, w.occluders[0].m_end = {4, 5, 6};
        w.occluders[1].m_start = {-7, 8, -9}, w.occluders[1].m_end = {10, -11, 12};
        for (CMapObjOccluder& o : w.occluders)
            kLinkToTail(&w.groups[0].m_occluderList, nullptr, &o);

        auto& list = reinterpret_cast<TSHashTable_CMapObjDef_HASHKEY_NONE*>(off::CMap::mapObjDefHash)->m_fulllist;
        Empty(list, FullLinkOffset());
        const float at[PrepWorld::kDefs] = {0.0f, 100.0f, 9000.0f};
        const uint32_t counts[PrepWorld::kDefs] = {3, 2, 0};
        for (uint32_t d = 0; d < PrepWorld::kDefs; ++d) {
            CMapObjDef& def = w.defs[d];
            def.m_owner = &w.root;
            def.m_bbox = Around(at[d], 10.0f);
            def.m_mat.a0 = def.m_mat.b1 = def.m_mat.c2 = def.m_mat.d3 = 1.0f;
            def.m_mat.a1 = 0.5f, def.m_mat.d0 = at[d] + 0.25f, def.m_mat.d1 = -3.0f, def.m_mat.d2 = 2.0f;
            Empty(def.m_mapObjDefGroupLinkList, offsetof(CMapBaseObjLink, m_refLink));
            w.groupCount[d] = counts[d];
            for (uint32_t g = 0; g < counts[d]; ++g) {
                CMapObjDefGroup& defGroup = w.defGroups[d][g];
                defGroup.m_groupNum = g;
                defGroup.m_bbox = g == 0 ? def.m_bbox : Around(at[d] + (g == 1 ? 30.0f : -30.0f), 10.0f);
                defGroup.m_sphere.c = {(defGroup.m_bbox.b.x + defGroup.m_bbox.t.x) / 2, 0, 0}, defGroup.m_sphere.r = 10.0f;
                Empty(defGroup.m_doodadDefLinkList, offsetof(CMapBaseObjLink, m_refLink));
                w.links[d][g].m_owner = &defGroup;
            }
            kLinkToTail(&list, nullptr, &def);
        }
        // A placement is prepared (its def groups linked) only once its root is loaded: Wow.exe reads the groups of a
        // prepared placement without checking the root (GetGroup gives null for a root not loaded).
        if (c.rootLoaded) {
            AddFlag(w.defs[0], MAPOBJ_FLAG_PREPARED);
            PrepLinkGroups(0);
        }
        if (c.disabled)
            AddFlag(w.defs[0], MAPOBJ_FLAG_DISABLED);
        if (c.change)
            c.change(w);
    }

    /// What the walk wrote: the root's distance and loaded flag, each group's distance, unused_0190 and loaded flag,
    /// each placement's flags and each def group's flags.
    std::vector<uint32_t> PrepMemory()
    {
        const PrepWorld& w = g_pw;
        std::vector<uint32_t> m{static_cast<uint32_t>(Bits(w.root.m_distToCamera)), static_cast<uint32_t>(w.root.m_isGroupLoaded)};
        for (const CMapObjGroup& g : w.groups)
            m.insert(m.end(), {static_cast<uint32_t>(Bits(g.m_distToCamera)), static_cast<uint32_t>(Bits(g.unused_0190)), g.m_unkLoadedFlag});
        for (uint32_t d = 0; d < PrepWorld::kDefs; ++d) {
            m.push_back(static_cast<uint32_t>(w.defs[d].m_flags));
            for (const CMapObjDefGroup& dg : w.defGroups[d])
                m.push_back(static_cast<uint32_t>(dg.m_flags));
        }
        return m;
    }

    struct PrepRun
    {
        std::vector<std::vector<uintptr_t>> calls;
        std::vector<uint32_t> memory;
    };

    PrepRun RunPrep(const PrepCase& c, bool wow)
    {
        PrepReset(c);
        *reinterpret_cast<int32_t*>(off::CMap::bPreload) = c.preload;
        *reinterpret_cast<int32_t*>(off::CMap::s_isStreamingMode) = c.streaming;
        *reinterpret_cast<CAaBox*>(off::CWorld::s_objectAreaOfInterest) = c.objectArea;
        *reinterpret_cast<CAaBox*>(off::CWorld::s_groupAreaOfInterest) = c.groupArea;
        *reinterpret_cast<C3Vector*>(off::World::s_currentWorldPos) = c.player;
        *reinterpret_cast<C3Vector*>(off::CWorldScene::s_camPos) = c.player;
        g_prep.clear();
        if (wow)
            reinterpret_cast<void(__cdecl*)(uint32_t)>(off::CMap::PrepareMapObjDefs)(c.addToScene);
        else
            native::CMap_PrepareMapObjDefs(c.addToScene);
        return {g_prep, PrepMemory()};
    }

    /// The case run by Wow.exe then by ours on the same placements; `wowRun` keeps Wow.exe's run.
    bool PrepAgree(const PrepCase& c, PrepRun* wowRun = nullptr)
    {
        const PrepRun wow = RunPrep(c, true);
        const PrepRun ours = RunPrep(c, false);
        if (wowRun)
            *wowRun = wow;
        if (wow.calls != ours.calls || wow.memory != ours.memory)
            std::printf("     %s: Wow.exe %zu calls, ours %zu; memory %s\n", c.what, wow.calls.size(), ours.calls.size(),
                        wow.memory == ours.memory ? "the same" : "differs");
        return wow.calls == ours.calls && wow.memory == ours.memory && !wow.calls.empty();
    }

    void CleanroomPrepare()
    {
        namespace lod = wxl_modern_wmo::lod;
        const std::pair<uintptr_t, const void*> stubs[] = {
            {off::CMapObj::ReadGroup, reinterpret_cast<const void*>(&PrepReadGroup)},
            {off::CMapObj::ReadGroup_7D85E0, reinterpret_cast<const void*>(&PrepReadGroupFull)},
            {off::CMapObj::WaitLoad, reinterpret_cast<const void*>(&PrepWaitLoad)},
            {off::CMapObj::WaitLoadGroup, reinterpret_cast<const void*>(&PrepWaitLoadGroup)},
            {off::CMap::PrepareMapObjDef, reinterpret_cast<const void*>(&PrepPrepareDef)},
            {off::CMapObj::InitDefGroup, reinterpret_cast<const void*>(&PrepInit)},
            {off::CMapObj::CreateRefs, reinterpret_cast<const void*>(&PrepRefs)},
            {off::CMap::FreeBaseObjLinksInBounds, reinterpret_cast<const void*>(&PrepFreeLinks)},
            {off::CBarrier::AddBarrierMapObjDefGroup, reinterpret_cast<const void*>(&PrepBarrierGroup)},
            {off::CBarrier::AddBarrier, reinterpret_cast<const void*>(&PrepBarrier)},
            {off::CWorldScene::AddMapObjDefGroup, reinterpret_cast<const void*>(&PrepAdd)},
            {off::CWorldView::AddOccluder, reinterpret_cast<const void*>(&PrepOccluder)},
        };
        for (const auto& [at, to] : stubs)
            stock::Stub(at, to);
        auto& sceneBox = *reinterpret_cast<CAaBox*>(off::CWorldScene::boundingBox);
        const CAaBox sceneBefore = sceneBox;
        sceneBox = {{-5000, -5000, -5000}, {50, 5000, 5000}};   // placement 1's groups (x 90 on) out of the scene
        ModernWmoLodSettings plain;
        plain.LodBases = false, plain.LodInteriorDoodads = false;
        lod::Configure(plain, true);
        lod::Forget();

        PrepCase c;
        PrepRun wow;
        c.what = "the stock walk";
        Check(PrepAgree(c, &wow) && PrepCount(12) >= 2 && PrepCount(1) != 0 && PrepCount(5) == 1 && PrepCount(10) == 1,
              "PrepareMapObjDefs, LodBases off: Wow.exe's calls and memory (two occluders, a read only without one under way, the "
              "unprepared placement prepared, the far one given its barrier)");
        c.addToScene = 0;
        c.what = "addToScene 0";
        Check(PrepAgree(c, &wow) && PrepCount(11) == 0 && PrepCount(12) == 0 && PrepCount(9) == 0 && PrepCount(10) == 1,
              "PrepareMapObjDefs, addToScene 0: Wow.exe's calls and memory (no scene, no group barrier, the placement's barrier kept)");
        c.addToScene = 0x100;
        c.what = "addToScene 0x100";
        Check(PrepAgree(c, &wow) && PrepCount(11) != 0, "PrepareMapObjDefs, addToScene 0x100 (low byte 0): read as true, as Wow.exe");
        c = PrepCase{};
        c.disabled = true;
        c.what = "disabled";
        Check(PrepAgree(c, &wow) && PrepCount(9) != 0, "PrepareMapObjDefs, a disabled placement: Wow.exe's calls and memory");
        c = PrepCase{};
        c.preload = 0;
        c.what = "waits";
        Check(PrepAgree(c, &wow) && PrepCount(4) == 1,
              "PrepareMapObjDefs, bPreload 0: Wow.exe's waits (group 1 inside the group area, group 2 outside it)");
        c.rootLoaded = 0;
        c.what = "root waited for";
        Check(PrepAgree(c, &wow) && PrepCount(3) != 0, "PrepareMapObjDefs, a root not loaded yet: waited for and prepared as by Wow.exe");
        c.streaming = 1;
        c.what = "streaming";
        Check(PrepAgree(c, &wow) && PrepCount(3) == 0 && PrepCount(4) == 0, "PrepareMapObjDefs, streaming mode: no wait, as Wow.exe");
        c = PrepCase{};
        c.rootLoaded = 0;
        c.what = "root not loaded, no wait";
        Check(PrepAgree(c, &wow) && PrepCount(5) == 0, "PrepareMapObjDefs, a root not loaded on the loading screen: as Wow.exe");

        c = PrepCase{};
        c.objectArea = {{-5000, -5000, -5000}, {20, 5000, 5000}};
        c.groupArea = {{-5000, -5000, -5000}, {-40, 5000, 5000}};
        c.preload = 0;
        c.what = "faces";
        Check(PrepAgree(c), "PrepareMapObjDefs, boxes touching the object and group areas by a face: as Wow.exe");

        const float nan = std::nanf("");
        c = PrepCase{};
        c.change = [](PrepWorld& w) {
            w.defGroups[0][1].m_bbox.b.x = std::nanf("");
            w.defs[1].m_bbox.t.y = std::nanf("");
        };
        c.what = "NaN in a box";
        const bool nanBox = PrepAgree(c);
        c = PrepCase{};
        c.objectArea.b.z = nan;
        c.what = "NaN in the area";
        const bool nanArea = PrepAgree(c);
        c = PrepCase{};
        c.player.x = nan;
        c.what = "NaN player";
        const bool nanPlayer = PrepAgree(c);
        c = PrepCase{};
        c.rootDistance = nan;
        c.what = "NaN distance";
        const bool nanDistance = PrepAgree(c, &wow);
        float wowDistance;
        std::memcpy(&wowDistance, &wow.memory[0], sizeof wowDistance);
        std::printf("     Wow.exe with the root's distance NaN: %s\n", std::isnan(wowDistance) ? "kept NaN" : "replaced");
        Check(nanBox && nanArea && nanPlayer && nanDistance,
              "PrepareMapObjDefs, NaN in a box, in the object area, in the player's position, in the root's distance: as Wow.exe");

        // Ours differs: a far interior group's doodads wait (InitDefGroup, no CreateRefs), then are made near.
        ModernWmoLodSettings deferred = plain;
        deferred.LodInteriorDoodads = true;
        lod::Configure(deferred, true);
        c = PrepCase{};
        c.preload = 0;
        c.objectArea = {{-50000, -5000, -5000}, {50000, 5000, 5000}};
        c.change = [](PrepWorld& w) { w.info[0].m_flags = 0x2000; };
        // Where CreateRefs was called for placement 0's group 0 (g_prep.size() when not), and whether its frees follow.
        auto refsOfGroup0 = [] {
            for (size_t i = 0; i < g_prep.size(); ++i)
                if (g_prep[i][0] == 7 && g_prep[i][4] == Addr(&g_pw.defGroups[0][0]))
                    return i;
            return g_prep.size();
        };
        auto freedAfter = [](size_t i) {
            return i + 1 < g_prep.size() && g_prep[i + 1] == std::vector<uintptr_t>{8, Addr(&g_pw.defGroups[0][0].m_bbox)};
        };
        c.player = {1000, 0, 0};
        RunPrep(c, true);
        const bool wowFarRefs = refsOfGroup0() != g_prep.size();
        RunPrep(c, false);
        const bool farInit = (g_pw.defGroups[0][0].m_flags & MAPOBJ_FLAG_GROUP_INIT) != 0;
        const bool farRefs = refsOfGroup0() != g_prep.size();
        const bool farFrees = std::find(g_prep.begin(), g_prep.end(),
                                        std::vector<uintptr_t>{8, Addr(&g_pw.defGroups[0][0].m_bbox)}) != g_prep.end();
        c.player = {1, 2, 3};
        RunPrep(c, false);
        const size_t nearRefs = refsOfGroup0();
        Check(wowFarRefs && farInit && !farRefs && !farFrees && nearRefs != g_prep.size() && freedAfter(nearRefs),
              "PrepareMapObjDefs, LodInteriorDoodads: a far interior group initialised without its doodads (Wow.exe makes them), "
              "made once near (CreateRefs, then FreeBaseObjLinksInBounds)");

        lod::Configure(ModernWmoLodSettings{}, true);
        lod::Forget();
        for (const auto& [at, to] : stubs)
            stock::Unstub(at);
        sceneBox = sceneBefore;
        Empty(reinterpret_cast<TSHashTable_CMapObjDef_HASHKEY_NONE*>(off::CMap::mapObjDefHash)->m_fulllist, FullLinkOffset());
        *reinterpret_cast<int32_t*>(off::CMap::bPreload) = 1;
        *reinterpret_cast<int32_t*>(off::CMap::s_isStreamingMode) = 0;
    }
