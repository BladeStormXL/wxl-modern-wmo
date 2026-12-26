// SPDX-License-Identifier: GPL-3.0-or-later
// The native test's unread bases: the walk of the placements (CMap::PrepareMapObjDefs) beside Wow.exe's own, a group
// drawn only at a level stood in for by its level 1, read again as a placement nears. Part of NativeStockTest.cpp:
// inside its anonymous namespace, after NativeLevels.inl.

    // What the walk asks of the client: reads, barriers, scene adds, doodads.
    std::vector<std::pair<int, uintptr_t>> g_walk;
    void __fastcall WalkReadGroup(CMapObj*, void*, uint32_t index) { g_walk.push_back({1, index}); }
    // The read of a kept base: the object in the slot at the time of the call, its read started.
    CMapObjGroup* g_readObject = nullptr;
    void __fastcall WalkReadKept(CMapObj* root, void*, uint32_t index, uint32_t)
    {
        g_walk.push_back({7, index});
        g_readObject = root->m_mapObjGroupArray[index];
        g_readObject->m_asyncObjPtr = reinterpret_cast<CAsyncObject*>(&g_readObject);
    }
    void __fastcall WalkWait(CMapObj*, void*) {}
    void __fastcall WalkWaitGroup(CMapObj*, void*, uint32_t) {}
    void __cdecl WalkPrepareDef(CMapObjDef*, CMapObj*) {}
    void __cdecl WalkInit(CMapObj*, CMapObjGroup*, CMapObjDef*, CMapObjDefGroup* g) { g_walk.push_back({2, g->m_groupNum}); }
    void __cdecl WalkRefs(CMapObj*, CMapObjGroup*, CMapObjDef*, CMapObjDefGroup* g) { g_walk.push_back({3, g->m_groupNum}); }
    void __cdecl WalkFreeLinks(CAaBox*) {}
    void __fastcall WalkBarrierGroup(void*, void*, CMapObjDefGroup* g, float) { g_walk.push_back({4, g->m_groupNum}); }
    void __fastcall WalkBarrier(void*, void*, const CAaBox*, float) { g_walk.push_back({5, 0}); }
    void __cdecl WalkAdd(CMapObjDef*, CMapObjDefGroup* g) { g_walk.push_back({6, g->m_groupNum}); }
    void __cdecl WalkOccluder(const C3Vector*, const C3Vector*) {}

    /// Where the hash's full list links a def: its hash object's m_linktofull.
    ptrdiff_t FullLinkOffset()
    {
        static CMapObjDef probe;
        auto& hashed = static_cast<TSHashObject_CMapObjDef_HASHKEY_NONE&>(probe);
        return reinterpret_cast<uint8_t*>(&hashed.m_linktofull) - reinterpret_cast<uint8_t*>(&probe);
    }

    using LinkToTailFn = void(__fastcall*)(void*, void*, void*);
    const auto kLinkToTail = reinterpret_cast<LinkToTailFn>(
        off::TSList_DBCache_GuildStats_C_int_HASHKEY_INT_DBCACHEHASH_TSGetExplicitLink_DBCache_GuildStats_C_int_HASHKEY_INT_DBCACHEHASH::LinkToTail);

    template <class List>
    void Empty(List& list, ptrdiff_t linkOffset)
    {
        list.m_linkoffset = linkOffset;
        list.m_terminator.m_prevLink = &list.m_terminator;
        list.m_terminator.m_next = reinterpret_cast<decltype(list.m_terminator.m_next)>(reinterpret_cast<uintptr_t>(&list.m_terminator) | 1);
    }

    /// A placement of `root` at a box around `at` with two def groups (radius 10: its base read within 355 yd).
    struct Walked
    {
        CMapObjDef def{};
        CMapObjDefGroup groups[2]{};
        CMapBaseObjLink links[2]{};

        void Place(CMapObj& root, float at)
        {
            def.m_owner = &root;
            def.m_flags = static_cast<MapObjFlag>(MAPOBJ_FLAG_PREPARED);
            def.m_bbox = {{at - 10, -10, -10}, {at + 10, 10, 10}};
            def.m_defGroups.m_count = 2;
            Empty(def.m_mapObjDefGroupLinkList, offsetof(CMapBaseObjLink, m_refLink));
            for (uint32_t i = 0; i < 2; ++i) {
                groups[i].m_groupNum = i;
                Empty(groups[i].m_doodadDefLinkList, offsetof(CMapBaseObjLink, m_refLink));
                groups[i].m_sphere.r = 10.0f;
                groups[i].m_bbox = def.m_bbox;
                def.m_defGroups.m_inline[i] = &groups[i];
                links[i].m_owner = &groups[i];
                kLinkToTail(&def.m_mapObjDefGroupLinkList, nullptr, &links[i]);
            }
            kLinkToTail(&reinterpret_cast<TSHashTable_CMapObjDef_HASHKEY_NONE*>(off::CMap::mapObjDefHash)->m_fulllist, nullptr, &def);
        }
    };

    void Walk(bool native, const C3Vector& player, const C3Vector& camera)
    {
        *reinterpret_cast<C3Vector*>(off::World::s_currentWorldPos) = player;
        *reinterpret_cast<C3Vector*>(off::CWorldScene::s_camPos) = camera;
        auto& group = *reinterpret_cast<CAaBox*>(off::CWorld::s_groupAreaOfInterest);
        group = {{player.x - 150, player.y - 150, player.z - 150}, {player.x + 150, player.y + 150, player.z + 150}};
        g_walk.clear();
        wxl_modern_wmo::lod::bases::Invalidate();
        if (native)
            native::CMap_PrepareMapObjDefs(true);
        else
            reinterpret_cast<void(__cdecl*)(uint32_t)>(off::CMap::PrepareMapObjDefs)(1);
    }

    void WalkCompleteRead()
    {
        reinterpret_cast<void(__cdecl*)(void*)>(g_levelAsync.m_userPostloadCallback)(g_levelAsync.m_userArg);
    }

    bool Did(int what, uintptr_t index) { return std::find(g_walk.begin(), g_walk.end(), std::make_pair(what, index)) != g_walk.end(); }

    /// Behind the stand-in (no loading screen, out of the client's group area): the base read into its kept object
    /// while the level keeps drawing, swapped back once made, its def group then initialised and given its doodads;
    /// inside the group area, the client's own read at once.
    void LodBasesBehind(CMapObj& root, CMapObjGroup& kept)
    {
        namespace lod = wxl_modern_wmo::lod;
        auto& preload = *reinterpret_cast<int32_t*>(off::CMap::bPreload);
        preload = 0;
        const C3Vector remote{-3000, 0, 0}, close{100, 0, 0};
        CMapObjGroup* standIn = root.m_mapObjGroupArray[0];
        Walk(true, remote, close);
        Check(root.m_mapObjGroupArray[0] == standIn && Did(7, 0) && g_readObject == &kept && Did(6, 0) && !Did(1, 0) && !Did(2, 0) && !Did(3, 0),
              "a placement nears: its base read into the kept object, the stand-in still drawn, no doodads yet");
        Walk(true, remote, close);
        Check(root.m_mapObjGroupArray[0] == standIn && !Did(7, 0) && Did(6, 0), "while it is read: the stand-in drawn, one read");
        kept.m_unkLoadedFlag |= 1, kept.m_asyncObjPtr = nullptr;
        Walk(true, remote, close);
        Check(root.m_mapObjGroupArray[0] == &kept && Did(2, 0) && Did(3, 0) && Did(6, 0) && lod::Find(&root, 0, 1)->refs == 0,
              "the base made: back in its slot, then its def group initialised and given its doodads, the level released");
        std::memset(&kept, 0, sizeof kept);
        Walk(true, remote, remote);
        Walk(true, close, close);
        Check(root.m_mapObjGroupArray[0] == &kept && Did(1, 0) && !Did(7, 0),
              "inside the client's group area (±150 yd of the player): the base back at once, the client's own read");
        std::memset(&kept, 0, sizeof kept);
        Walk(true, remote, remote);
        preload = 1;
    }

    // The client's frees of a def group's doodads, counted.
    int g_linksFreed = 0, g_purged = 0;
    void __cdecl FreeLinkCounted(CMapBaseObjLink*) { ++g_linksFreed; }
    void __cdecl PurgeCounted(CMapDoodadDef*) { ++g_purged; }

    /// A base far away for 30 s freed (its doodads, its data), its level standing in again; come back: read again,
    /// its doodads made again; the group heap untouched.
    void LodBasesFree(CMapObj& root, CMapObjGroup& kept, Walked& here)
    {
        namespace bases = wxl_modern_wmo::lod::bases;
        auto& preload = *reinterpret_cast<int32_t*>(off::CMap::bPreload);
        preload = 0;
        stock::Stub(off::CMap::FreeBaseObjLink, reinterpret_cast<const void*>(&FreeLinkCounted));
        stock::Stub(off::CMapDoodadDef::Purge, reinterpret_cast<const void*>(&PurgeCounted));
        const C3Vector remote{-3000, 0, 0}, close{100, 0, 0};
        const int heap = groupheap::g_live;
        auto bringBase = [&] {
            Walk(true, remote, close);   // read behind the stand-in
            kept.m_unkLoadedFlag |= 1, kept.m_asyncObjPtr = nullptr, kept.m_fileSize = 4096;
            Walk(true, remote, close);   // swapped back, its def group set up
        };
        bringBase();
        static CMapBaseObjLink doodadLinks[2];
        static CMapDoodadDef doodads[2];
        std::memset(doodadLinks, 0, sizeof doodadLinks), std::memset(doodads, 0, sizeof doodads);
        for (int i = 0; i < 2; ++i) {
            doodadLinks[i].m_owner = &doodads[i];
            kLinkToTail(&here.groups[0].m_doodadDefLinkList, nullptr, &doodadLinks[i]);
        }
        here.groups[0].m_flags = static_cast<MapObjFlag>(here.groups[0].m_flags | MAPOBJ_FLAG_GROUP_INIT | MAPOBJ_FLAG_REFS_CREATED);
        g_linksFreed = g_purged = 0;
        const bases::Counters before = bases::Now();
        Walk(true, remote, remote);
        bases::Age(10.0f);
        Walk(true, remote, remote);
        Check(root.m_mapObjGroupArray[0] == &kept && (kept.m_unkLoadedFlag & 1) && bases::Now().freed == before.freed,
              "a base far away for 10 s: kept");
        bases::Age(21.0f);
        Walk(true, remote, remote);
        Check(bases::Now().freed == before.freed + 1 && bases::Now().freedBytes == before.freedBytes + 4096 && g_linksFreed == 2 &&
                  g_purged == 2 && !(kept.m_unkLoadedFlag & 1) &&
                  !(here.groups[0].m_flags & (MAPOBJ_FLAG_GROUP_INIT | MAPOBJ_FLAG_REFS_CREATED)),
              "past 30 s: freed (2 doodad links freed and purged, its 4,096 bytes counted, its def group to be set up again)");
        Walk(true, remote, remote);
        Check(root.m_mapObjGroupArray[0] != &kept && Did(6, 0) && !Did(1, 0), "then its level stands in again, no base read");
        bringBase();
        Check(root.m_mapObjGroupArray[0] == &kept && Did(2, 0) && Did(3, 0) && groupheap::g_live == heap,
              "come back: read again behind its level, its def group set up and its doodads made again; the group heap untouched");
        stock::Unstub(off::CMap::FreeBaseObjLink);
        stock::Unstub(off::CMapDoodadDef::Purge);
        std::memset(&kept, 0, sizeof kept);
        Walk(true, remote, remote);
        preload = 1;
    }

#include "NativeLodDoodads.inl"
#include "NativeDoodadLight.inl"
#include "NativeHorizon.inl"

    /// The plan's cost: 12,686 placements of two groups each, half within reach of the camera.
    void BenchPlan(CMapObj& root)
    {
        namespace bases = wxl_modern_wmo::lod::bases;
        static std::vector<Walked> many;
        many.clear();
        many.reserve(12686);
        for (int i = 0; i < 12686; ++i) {
            many.emplace_back();
            many.back().Place(root, (i % 2) ? 10.0f * (i % 30) : 2000.0f + i);
        }
        *reinterpret_cast<C3Vector*>(off::World::s_currentWorldPos) = C3Vector{-3000, 0, 0};
        *reinterpret_cast<C3Vector*>(off::CWorldScene::s_camPos) = C3Vector{0, 0, 0};
        auto& preload = *reinterpret_cast<int32_t*>(off::CMap::bPreload);
        preload = 0;
        LARGE_INTEGER f, a, b;
        QueryPerformanceFrequency(&f);
        auto time = [&](bool force) {
            QueryPerformanceCounter(&a);
            for (int i = 0; i < 300; ++i)
                bases::Plan(force);
            QueryPerformanceCounter(&b);
            return 1000.0 * static_cast<double>(b.QuadPart - a.QuadPart) / static_cast<double>(f.QuadPart) / 300.0;
        };
        const double full = time(true);
        const uint32_t before = bases::Now().plans;
        const double steady = time(false);
        const uint32_t made = bases::Now().plans - before;
        auto& camera = *reinterpret_cast<C3Vector*>(off::CWorldScene::s_camPos);
        bases::Plan(true);
        const uint32_t at = bases::Now().plans;
        camera.x += 5.0f, bases::Plan();
        const bool kept = bases::Now().plans == at;
        camera.x += 6.0f, bases::Plan();
        const bool again = bases::Now().plans == at + 1;
        std::printf("     the plan over 12,686 placements (25,372 def groups): %.3f ms made, %.4f ms a frame standing still "
                    "(%u plans in 300 frames)\n", full, steady, made);
        Check(made == 10 && kept && again,
              "the plan made again every 30 frames standing still, or once the camera has moved 10 yd (5: kept, 11: made)");
        preload = 1;
        Empty(reinterpret_cast<TSHashTable_CMapObjDef_HASHKEY_NONE*>(off::CMap::mapObjDefHash)->m_fulllist, FullLinkOffset());
    }

    /// The walk with LodBases: a far group of a root with levels not read and stood in for by its level 1, read again
    /// as the camera or another placement nears; the barrier as the client's for a group not there yet; the walk
    /// without LodBases the same as Wow.exe's; the base objects back with the root.
    void LodBases()
    {
        namespace lod = wxl_modern_wmo::lod;
        static const std::map<uint32_t, std::string> names = {{6300, "world\\wmo\\x\\walk_000_lod1.wmo"}};
        g_lodNames = &names;
        g_levelFiles.clear();
        g_files.insert(names.at(6300)), g_levelFiles[names.at(6300)] = LevelFile(0, 0, false);
        LevelLayer();
        const std::pair<uintptr_t, const void*> stubs[] = {
            {off::CMapObj::ReadGroup, reinterpret_cast<const void*>(&WalkReadGroup)},
            {off::CMapObj::ReadGroup_7D85E0, reinterpret_cast<const void*>(&WalkReadKept)},
            {off::CMapObj::WaitLoad, reinterpret_cast<const void*>(&WalkWait)},
            {off::CMapObj::WaitLoadGroup, reinterpret_cast<const void*>(&WalkWaitGroup)},
            {off::CMap::PrepareMapObjDef, reinterpret_cast<const void*>(&WalkPrepareDef)},
            {off::CMapObj::InitDefGroup, reinterpret_cast<const void*>(&WalkInit)},
            {off::CMapObj::CreateRefs, reinterpret_cast<const void*>(&WalkRefs)},
            {off::CMap::FreeBaseObjLinksInBounds, reinterpret_cast<const void*>(&WalkFreeLinks)},
            {off::CBarrier::AddBarrierMapObjDefGroup, reinterpret_cast<const void*>(&WalkBarrierGroup)},
            {off::CBarrier::AddBarrier, reinterpret_cast<const void*>(&WalkBarrier)},
            {off::CWorldScene::AddMapObjDefGroup, reinterpret_cast<const void*>(&WalkAdd)},
            {off::CWorldView::AddOccluder, reinterpret_cast<const void*>(&WalkOccluder)},
        };
        for (const auto& [at, to] : stubs)
            stock::Stub(at, to);
        *reinterpret_cast<CAaBox*>(off::CWorld::s_objectAreaOfInterest) = {{-5000, -5000, -5000}, {5000, 5000, 5000}};
        *reinterpret_cast<CAaBox*>(off::CWorldScene::boundingBox) = {{-5000, -5000, -5000}, {5000, 5000, 5000}};
        *reinterpret_cast<int32_t*>(off::CMap::s_isStreamingMode) = 0;
        *reinterpret_cast<int32_t*>(off::CMap::bPreload) = 1;
        Empty(reinterpret_cast<TSHashTable_CMapObjDef_HASHKEY_NONE*>(off::CMap::mapObjDefHash)->m_fulllist,
              FullLinkOffset());

        // Group 0 with a level-1 file, group 1 without: both exterior, no liquid; their base objects unread.
        Bytes rootFile = WithLevels(MakeNewerRoot(2), 0x10, 2, {5300, 5301, 6300, 0}, false);
        static CMapObj root;
        std::memset(&root, 0, sizeof root);
        root.m_pWmoData = rootFile.data();
        root.m_wmoFileSize = static_cast<int32_t>(rootFile.size());
        std::strcpy(root.m_wmoName, "world\\wmo\\x\\walk.wmo");
        InitList(root);
        native::CMapObj_Load(&root, nullptr);
        native::CMapObj_CreateMaterials(&root, nullptr);
        root.m_isGroupLoaded = 1;
        root.m_groupInfo[0].m_flags = root.m_groupInfo[1].m_flags = 0x8;
        static CMapObjGroup unread[2];
        std::memset(unread, 0, sizeof unread);
        root.m_mapObjGroupArray[0] = &unread[0], root.m_mapObjGroupArray[1] = &unread[1];
        static Walked here;
        here = Walked{};
        here.Place(root, 0.0f);

        // Without LodBases: the walk is Wow.exe's.
        const C3Vector away{1000, 0, 0}, close{100, 0, 0};
        ModernWmoLodSettings s;
        s.LodBases = false;
        lod::Configure(s, true);
        lod::Forget();
        Walk(false, away, away);
        const auto theirs = g_walk;
        Walk(true, away, away);
        Check(g_walk == theirs && Did(1, 0) && Did(1, 1), "LodBases off: the native walk asks what Wow.exe's asks (every base read)");

        s.LodBases = true;
        lod::Configure(s, true);
        // A level found not drawable once its file is read: nothing would ever stand in, so the base is read, near or far.
        g_levelFiles[names.at(6300)] = LevelFile(0, 0, true);
        lod::Forget();
        Walk(true, away, away);
        const bool asked = !Did(1, 0) && lod::Find(&root, 0, 1);
        WalkCompleteRead();
        Walk(true, away, away);
        const bool read = Did(1, 0);
        Walk(true, away, away);
        Check(asked && read && Did(1, 0) && root.m_mapObjGroupArray[0] == &unread[0] && lod::Find(&root, 0, 1)->state == lod::LevelState::kNotDrawable,
              "a level refused by its load after it was asked: its base read by the client in its place, never a group waiting for ever");
        // And it stays: freed far away, it would be read again at once, the building gone meanwhile.
        auto& preload = *reinterpret_cast<int32_t*>(off::CMap::bPreload);
        preload = 0;
        unread[0].m_unkLoadedFlag |= 1;
        Walk(true, away, away);
        lod::bases::Age(31.0f);
        Walk(true, away, away);
        Check(root.m_mapObjGroupArray[0] == &unread[0] && (unread[0].m_unkLoadedFlag & 1) && lod::bases::Now().freed == 0,
              "a base whose level cannot be drawn: kept however far, with nothing to stand in for it");
        std::memset(&unread[0], 0, sizeof unread[0]);
        preload = 1;
        g_levelFiles[names.at(6300)] = LevelFile(0, 0, false);

        lod::Forget();
        Walk(true, away, away);
        const lod::Level* level = lod::Find(&root, 0, 1);
        Check(!Did(1, 0) && Did(1, 1) && level && level->state == lod::LevelState::kLoading && Did(4, 0) && !Did(6, 0),
              "far: group 0's base not read, its level 1 asked (no scene add until it is made); group 1 (no level file) read");
        WalkCompleteRead();
        Walk(true, away, away);
        CMapObjGroup* standIn = root.m_mapObjGroupArray[0];
        Check(standIn == lod::Find(&root, 0, 1)->group && standIn != &unread[0] && !Did(1, 0) && Did(6, 0) && !Did(3, 0) &&
                  reinterpret_cast<CMapObjGroup*(__fastcall*)(CMapObj*, void*, int32_t, int32_t)>(off::CMapObj::GetGroup)(&root, nullptr, 0, 0) == standIn &&
                  standIn->m_cAaBspNodePtr1.m_nNodes == 1 && standIn->m_cAaBspNodePtr1.m_nNodeFaceIndices == 0,
              "level 1 made: it stands in the slot (GetGroup gives it, a BSP of one empty leaf), the group in the scene, no base read, no doodads");

        Walk(true, away, close);
        Check(root.m_mapObjGroupArray[0] == &unread[0] && Did(1, 0) && lod::Find(&root, 0, 1)->refs == 0 && lod::bases::Now().restored == 1,
              "on the loading screen, the camera within 355 yd: the base object back in the slot at once, read by the client");

        // A second placement of the same root near the player keeps the base for both.
        Walk(true, away, away);
        Check(root.m_mapObjGroupArray[0] != &unread[0], "far again: stood in for");
        static Walked there;
        there = Walked{};
        there.Place(root, 900.0f);
        Walk(true, away, away);
        Check(root.m_mapObjGroupArray[0] == &unread[0] && Did(1, 0), "another placement of the root near the player: the base read");
        Walk(true, C3Vector{-3000, 0, 0}, C3Vector{-3000, 0, 0});
        Check(root.m_mapObjGroupArray[0] != &unread[0], "both placements far: stood in for again");
        LodBasesBehind(root, unread[0]);
        LodBasesFree(root, unread[0], here);
        BenchPlan(root);

        lod::ReleaseRoot(&root);
        Check(root.m_mapObjGroupArray[0] == &unread[0] && lod::bases::Now().standing == 0 && lod::Now().live == 0,
              "the root freed: its base objects back in their slots, the level freed");
        bind::ReleaseRoot(&root);
        lod::Configure(ModernWmoLodSettings{}, true);
        lod::Forget();
        for (const auto& [at, to] : stubs)
            stock::Unstub(at);
        Empty(reinterpret_cast<TSHashTable_CMapObjDef_HASHKEY_NONE*>(off::CMap::mapObjDefHash)->m_fulllist,
              FullLinkOffset());
        g_lodNames = nullptr;
        FileLayer();
        LodDoodads();
        DoodadLight();
        SelectLights();
        Horizon();
    }
