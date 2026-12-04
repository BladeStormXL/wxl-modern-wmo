// SPDX-License-Identifier: GPL-3.0-or-later
// The native test's horizon: the native RenderHorizon beside Wow.exe's over stock roots, past the client's 256 groups,
// and a root with levels drawn at its coarsest without its base read. Part of NativeStockTest.cpp, through
// NativeLodBases.inl: inside its anonymous namespace.

    // The horizon draw's device and client calls, recorded in order with their arguments.
    std::vector<std::vector<uintptr_t>> g_horizon;
    std::vector<CMapObjGroup*> g_horizonGroups;
    std::vector<C44Matrix*> g_horizonMatrices;
    uintptr_t Bits(float f)
    {
        uint32_t u;
        std::memcpy(&u, &f, 4);
        return u;
    }
    void __fastcall HorizonSetProjection(void*, void*, const C44Matrix* m) { g_horizon.push_back({1, Bits(m->a0)}); }
    void __cdecl HorizonProjection(C44Matrix* m) { g_horizon.push_back({2}), m->a0 = 2.0f; }
    void __cdecl HorizonViewport(float a, float b, float c, float d, float e, float f)
    {
        g_horizon.push_back({3, Bits(a), Bits(b), Bits(c), Bits(d), Bits(e), Bits(f)});
    }
    void __fastcall HorizonRsPush(void*, void*) { g_horizon.push_back({4}); }
    void __fastcall HorizonRsPop(void*, void*) { g_horizon.push_back({5}); }
    void __fastcall HorizonPushAndSet(void*, void*, uint32_t xform, const C44Matrix* m)
    {
        g_horizon.push_back({6, xform, Bits(m->d0), Bits(m->d1), Bits(m->d2)});
    }
    void __cdecl HorizonLowDetail(void* area) { g_horizon.push_back({7, reinterpret_cast<uintptr_t>(area)}); }
    void __fastcall HorizonReadGroup(CMapObj* root, void*, uint32_t index) { g_horizon.push_back({8, reinterpret_cast<uintptr_t>(root), index}); }
    void __cdecl HorizonDraw(CMapObjGroup** groups, uint32_t count, C44Matrix** matrices, const C44Matrix* world, int32_t* a5)
    {
        g_horizon.push_back({9, count, static_cast<uintptr_t>(*a5), Bits(world->d0), Bits(world->d1), Bits(world->d2)});
        g_horizonGroups.assign(groups, groups + count);
        g_horizonMatrices.assign(matrices, matrices + count);
    }
    void* g_horizonVtable[64];
    alignas(16) uint8_t g_horizonDevice[sizeof(CGxDevice)];

    using AddFn = void(__cdecl*)(void*);
    auto& HorizonList() { return reinterpret_cast<CSortTable*>(off::CWorldScene::sortTable)->m_horizonMapObjList; }
    auto& HorizonAreas() { return reinterpret_cast<CSortTable*>(off::CWorldScene::sortTable)->m_horizonChunkList; }
    bool HorizonEmpty()
    {
        return (reinterpret_cast<uintptr_t>(HorizonList().m_terminator.m_next) & 1) &&
               (reinterpret_cast<uintptr_t>(HorizonAreas().m_terminator.m_next) & 1);
    }
    void List(std::initializer_list<CMapObjDef*> defs, CMapAreaLow* area = nullptr)
    {
        for (CMapObjDef* def : defs)
            reinterpret_cast<AddFn>(off::CWorldScene::AddHorizonMapObjDef)(def);
        if (area)
            reinterpret_cast<AddFn>(off::CWorldScene::AddHorizonChunk)(area);
    }
    void Draw(bool wow)
    {
        g_horizon.clear(), g_horizonGroups.clear(), g_horizonMatrices.clear();
        if (wow)
            reinterpret_cast<void(__cdecl*)()>(off::CWorldScene::RenderHorizon)();
        else
            native::CWorldScene_RenderHorizon();
    }
    size_t Reads(const CMapObj* root)
    {
        return static_cast<size_t>(std::count_if(g_horizon.begin(), g_horizon.end(), [&](const auto& c) {
            return c[0] == 8 && c[1] == reinterpret_cast<uintptr_t>(root);
        }));
    }

    /// A stock root of `count` groups in `groups`: exterior and read, but the interior and unread ones named.
    void StockHorizonRoot(CMapObj& root, CMapObjGroup* groups, int32_t count, int32_t interior = -1, int32_t unread = -1)
    {
        std::memset(&root, 0, sizeof root);
        root.m_isGroupLoaded = 1;
        root.m_groupInfoCount = count;
        for (int32_t i = 0; i < count; ++i) {
            std::memset(&groups[i], 0, sizeof groups[i]);
            groups[i].m_unkLoadedFlag = i == unread ? 0 : 1;
            groups[i].m_flags = static_cast<decltype(groups[i].m_flags)>(i == interior ? 0x2000 : 0x8);
            root.m_mapObjGroupArray[i] = &groups[i];
        }
    }

    /// The horizon: stock roots drawn by the native as by Wow.exe (its calls in order, the reads of unread groups, the
    /// lists emptied); 600 groups drawn, past the 256 Wow.exe's arrays hold; a root with levels drawn at its coarsest,
    /// its base never read, the level given back 1 s after it leaves the horizon; LOD off, the client's way.
    void Horizon()
    {
        namespace lod = wxl_modern_wmo::lod;
        auto& device = *reinterpret_cast<CGxDevice**>(off::g_theGxDevicePtr);
        CGxDevice* const deviceBefore = device;
        std::memset(g_horizonDevice, 0, sizeof g_horizonDevice);
        for (void*& slot : g_horizonVtable)
            slot = nullptr;
        g_horizonVtable[40] = reinterpret_cast<void*>(&HorizonSetProjection);
        *reinterpret_cast<void***>(g_horizonDevice) = g_horizonVtable;
        device = reinterpret_cast<CGxDevice*>(g_horizonDevice);
        const std::pair<uintptr_t, const void*> stubs[] = {
            {off::CWorldScene::BuildHorizonProjection, reinterpret_cast<const void*>(&HorizonProjection)},
            {off::GxXformSetViewport, reinterpret_cast<const void*>(&HorizonViewport)},
            {off::CGxDevice::RsPush, reinterpret_cast<const void*>(&HorizonRsPush)},
            {off::CGxDevice::RsPop, reinterpret_cast<const void*>(&HorizonRsPop)},
            {off::CGxDevice::XformPushAndSet, reinterpret_cast<const void*>(&HorizonPushAndSet)},
            {off::CMap::RenderLowDetail, reinterpret_cast<const void*>(&HorizonLowDetail)},
            {off::CMapObj::ReadGroup, reinterpret_cast<const void*>(&HorizonReadGroup)},
            {off::CMapObj::RenderMapObjGroupsColor, reinterpret_cast<const void*>(&HorizonDraw)},
        };
        for (const auto& [at, to] : stubs)
            stock::Stub(at, to);
        Empty(HorizonList(), offsetof(CMapObjDef, m_horizonLink));
        Empty(HorizonAreas(), offsetof(CMapAreaLow, m_horizonLink));
        *reinterpret_cast<C3Vector*>(off::CWorldScene::s_camPos) = {100.0f, 200.0f, 30.0f};

        // Stock roots: two placements of a root with an interior and an unread group, and a low-detail area.
        static CMapObj stockRoot;
        static CMapObjGroup stockGroups[3];
        StockHorizonRoot(stockRoot, stockGroups, 3, 1, 2);
        static CMapObjDef a, b;
        static CMapAreaLow area;
        std::memset(&a, 0, sizeof a), std::memset(&b, 0, sizeof b), std::memset(&area, 0, sizeof area);
        a.m_owner = b.m_owner = &stockRoot;
        List({&a, &b}, &area);
        Draw(true);
        const auto wowCalls = g_horizon;
        const auto wowGroups = g_horizonGroups;
        const auto wowMatrices = g_horizonMatrices;
        const bool wowEmptied = HorizonEmpty();
        List({&a, &b}, &area);
        Draw(false);
        Check(wowEmptied && HorizonEmpty() && g_horizon == wowCalls && g_horizonGroups == wowGroups && g_horizonMatrices == wowMatrices &&
                  wowGroups.size() == 2 && wowGroups[0] == &stockGroups[0] && wowMatrices[1] == &b.m_mat && Reads(&stockRoot) == 2,
              "stock roots: the native horizon makes Wow.exe's calls in order (projection, viewport, the area, a read of each "
              "unread group, one draw of the exterior groups), its lists emptied");

        // Past 256: two placements of a root of 300 exterior groups.
        static CMapObj wide;
        static CMapObjGroup wideGroups[300];
        StockHorizonRoot(wide, wideGroups, 300);
        static CMapObjDef c, d;
        std::memset(&c, 0, sizeof c), std::memset(&d, 0, sizeof d);
        c.m_owner = d.m_owner = &wide;
        List({&c, &d});
        Draw(false);
        bool inOrder = g_horizonGroups.size() == 600;
        for (size_t i = 0; inOrder && i < 600; ++i)
            inOrder = g_horizonGroups[i] == &wideGroups[i % 300] && g_horizonMatrices[i] == (i < 300 ? &c.m_mat : &d.m_mat);
        Check(inOrder && HorizonEmpty() && lod::horizon::Now().mostGroups == 600,
              "600 groups on the horizon (Wow.exe's arrays hold 256): every one drawn in its placement's order, no overrun");

        // A root with levels: group 0 exterior with levels 1 and 2, group 1 interior without a level file.
        static const std::map<uint32_t, std::string> names = {{6400, "world\\wmo\\x\\sky_000_lod1.wmo"},
                                                              {7400, "world\\wmo\\x\\sky_000_lod2.wmo"}};
        g_lodNames = &names;
        g_levelFiles.clear();
        for (const auto& [id, name] : names)
            g_files.insert(name), g_levelFiles[name] = LevelFile(0, 0, false);
        LevelLayer();
        stock::Stub(off::CMapObj::ReadGroup, reinterpret_cast<const void*>(&HorizonReadGroup));
        lod::Configure(ModernWmoLodSettings{}, true);
        lod::Forget();
        Bytes rootFile = WithLevels(MakeNewerRoot(2), 0x10, 3, {5400, 5401, 6400, 0, 7400, 0}, false);
        static CMapObj root;
        std::memset(&root, 0, sizeof root);
        root.m_pWmoData = rootFile.data();
        root.m_wmoFileSize = static_cast<int32_t>(rootFile.size());
        std::strcpy(root.m_wmoName, "world\\wmo\\x\\sky.wmo");
        InitList(root);
        native::CMapObj_Load(&root, nullptr);
        native::CMapObj_CreateMaterials(&root, nullptr);
        root.m_groupInfo[0].m_flags = (root.m_groupInfo[0].m_flags | 0x8) & ~0x2000u;
        root.m_groupInfo[1].m_flags = (root.m_groupInfo[1].m_flags | 0x2000) & ~0x8u;
        static CMapObjGroup unread[2];
        std::memset(unread, 0, sizeof unread);
        root.m_isGroupLoaded = 1;
        root.m_mapObjGroupArray[0] = &unread[0], root.m_mapObjGroupArray[1] = &unread[1];
        static CMapObjDef distant;
        std::memset(&distant, 0, sizeof distant);
        distant.m_owner = &root;

        List({&distant});
        Draw(false);
        const lod::Level* coarsest = lod::Find(&root, 0, 2);
        Check(Reads(&root) == 0 && g_horizonGroups.empty() && coarsest && coarsest->state == lod::LevelState::kLoading &&
                  !lod::Find(&root, 0, 1) && !lod::Find(&root, 1, 2),
              "a root with levels on the horizon: its coarsest level asked (level 2), its base never read, nothing drawn while it loads");
        reinterpret_cast<void(__cdecl*)(void*)>(g_levelAsync.m_userPostloadCallback)(g_levelAsync.m_userArg);
        List({&distant});
        Draw(false);
        Check(g_horizonGroups.size() == 1 && g_horizonGroups[0] == coarsest->group && g_horizonMatrices[0] == &distant.m_mat &&
                  coarsest->refs == 1 && Reads(&root) == 0,
              "once read: its level 2 group drawn under its placement's matrix, held once, still no base read");
        lod::Tick(0.5f);
        const uint32_t heldListed = coarsest->refs;
        lod::Tick(1.0f);
        Check(heldListed == 1 && coarsest->refs == 0, "off the horizon 1.5 s: its level given back (kept 0.5 s)");

        lod::Configure(ModernWmoLodSettings{}, false);   // LOD off: its frame pass not installed
        List({&distant});
        Draw(false);
        Check(Reads(&root) == 2 && g_horizonGroups.empty(), "LOD off: the root on the horizon as the client has it (its groups read)");

        lod::Configure(ModernWmoLodSettings{}, true);
        lod::ReleaseRoot(&root);
        bind::ReleaseRoot(&root);
        lod::Forget();
        g_lodNames = nullptr;
        FileLayer();
        for (const auto& [at, to] : stubs)
            stock::Unstub(at);
        device = deviceBefore;
    }
