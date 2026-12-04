// SPDX-License-Identifier: GPL-3.0-or-later
// The native test's deferred interior doodads (LodInteriorDoodads) through the native CreateRefs. Part of
// NativeStockTest.cpp, through NativeLodBases.inl: inside its anonymous namespace.

    /// An interior group's doodads: deferred past level 1's start, then made in MODR order a budget a frame; every one
    /// at once on the loading screen, and with LodInteriorDoodads off (as the client).
    void LodDoodads()
    {
        namespace doodads = wxl_modern_wmo::lod::doodads;
        static CMapObj root;
        static SMODoodadDef records[8];
        static SMODoodadSet set;
        static SMOGroupInfo info;
        static char names[] = "a.m2";
        std::memset(&root, 0, sizeof root), std::memset(records, 0, sizeof records), std::memset(&set, 0, sizeof set);
        std::memset(&info, 0, sizeof info);
        root.m_isGroupLoaded = 1;
        root.m_doodadDefList = records, root.m_doodadDefCount = 8, root.m_doodadNameList = names;
        set.m_startIdx = 0, set.m_count = 8;
        root.m_doodadSetList = &set, root.m_doodadSetCount = 1;
        info.m_flags = 0x2000;
        root.m_groupInfo = &info, root.m_groupInfoCount = 1;
        static uint16_t modr[8] = {4, 2, 7, 1, 0, 3, 6, 5};
        static CMapObjGroup group;
        std::memset(&group, 0, sizeof group);
        group.m_doodadRefList = modr, group.m_doodadRefListCount = 8;
        static CMapObjDef def;
        static CMapObjDefGroup defGroup;
        auto fresh = [&] {
            std::memset(&def, 0, sizeof def), std::memset(&defGroup, 0, sizeof defGroup);
            defGroup.m_bbox = {{-10, -10, -10}, {10, 10, 10}}, defGroup.m_sphere.r = 10.0f;
            Empty(defGroup.m_doodadDefLinkList, offsetof(CMapBaseObjLink, m_refLink));
            g_placed.clear();
        };
        auto order = [] { std::vector<uint32_t> o; for (const Placed& p : g_placed) o.push_back(p.ref); return o; };
        const std::vector<uint32_t> all(std::begin(modr), std::end(modr));
        auto& preload = *reinterpret_cast<int32_t*>(off::CMap::bPreload);
        auto& player = *reinterpret_cast<C3Vector*>(off::World::s_currentWorldPos);
        auto& camera = *reinterpret_cast<C3Vector*>(off::CWorldScene::s_camPos);
        preload = 0;
        ModernWmoLodSettings s;
        s.LodInteriorDoodads = true, s.LodDoodadsPerFrame = 3;
        wxl_modern_wmo::lod::Configure(s, true);
        fresh();
        player = camera = C3Vector{1000, 0, 0};
        const bool deferredFar = doodads::Deferred(&root, &defGroup);
        player = camera = C3Vector{100, 0, 0};
        const bool deferredNear = doodads::Deferred(&root, &defGroup);
        info.m_flags = 0x8;
        player = camera = C3Vector{1000, 0, 0};
        const bool deferredExterior = doodads::Deferred(&root, &defGroup);
        info.m_flags = 0x2000;
        Check(deferredFar && !deferredNear && !deferredExterior,
              "an interior group's doodads wait past level 1's start (300 yd); near, or an exterior group: made");
        std::vector<size_t> perFrame;
        for (int frame = 0; frame < 4 && !(defGroup.m_flags & MAPOBJ_FLAG_REFS_CREATED); ++frame) {
            doodads::BeginFrame();
            const size_t before = g_placed.size();
            native::CMapObj_CreateRefs(&root, &group, &def, &defGroup);
            perFrame.push_back(g_placed.size() - before);
        }
        Check(order() == all && perFrame == std::vector<size_t>{3, 3, 2} && (defGroup.m_flags & MAPOBJ_FLAG_REFS_CREATED),
              "then made in MODR order, 3 a frame (3, 3, 2), the group marked done on the last");
        fresh();
        preload = 1;
        doodads::BeginFrame();
        native::CMapObj_CreateRefs(&root, &group, &def, &defGroup);
        Check(order() == all && (defGroup.m_flags & MAPOBJ_FLAG_REFS_CREATED), "on the loading screen: every one at once");
        preload = 0;
        fresh();
        wxl_modern_wmo::lod::Configure(ModernWmoLodSettings{}, true);
        doodads::BeginFrame();
        native::CMapObj_CreateRefs(&root, &group, &def, &defGroup);
        Check(order() == all && (defGroup.m_flags & MAPOBJ_FLAG_REFS_CREATED) && !doodads::Deferred(&root, &defGroup),
              "LodInteriorDoodads off: never deferred, every one at once (the client's way)");
        preload = 1;
    }
