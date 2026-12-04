// SPDX-License-Identifier: GPL-3.0-or-later
// The native test's LOD draw: the level put in the root's slot for the group's draw, as the observer of
// CMapObj::RenderGroup makes it. Part of NativeStockTest.cpp: inside its anonymous namespace, after NativeLevels.inl.

    /// A placement of `root` with its def groups, as the client prepares them (radius 10).
    struct Placement
    {
        CMapObjDef def{};
        CMapObjDefGroup groups[2]{};
        CMapObjGroup base[2]{};

        explicit Placement(CMapObj& root)
        {
            def.m_owner = &root;
            def.m_defGroups.m_count = 2;
            for (uint32_t i = 0; i < 2; ++i) {
                groups[i].m_groupNum = i;
                groups[i].m_sphere.r = 10.0f;
                def.m_defGroups.m_inline[i] = &groups[i];
                root.m_mapObjGroupArray[i] = &base[i];
            }
        }
    };

    /// What the client's draw of a group finds in the root's slot (`kNotDrawn` when it is not made), the slot checked
    /// back at the base after.
    const CMapObjGroup* const kNotDrawn = reinterpret_cast<const CMapObjGroup*>(1);
    bool g_slotsRestored = true;

    /// The frame's camera, its target and the player at the origin (CWorldScene::s_camPos, camTarget,
    /// World::s_currentWorldPos): a def group's level distance is then its box's distance from the origin
    /// (lod/Draw.cpp StepLevel, since cc1455b and ab41fee; the client's m_distanceToCamera no longer read).
    void ViewAtOrigin()
    {
        for (const uintptr_t at : {off::CWorldScene::s_camPos, off::CWorldScene::camTarget, off::World::s_currentWorldPos})
            *reinterpret_cast<C3Vector*>(at) = C3Vector{0.0f, 0.0f, 0.0f};
    }

    /// The def group's box `distance` yards from the origin along x.
    void PlaceAt(CMapObjDefGroup& group, float distance)
    {
        group.m_bbox.b = C3Vector{distance, -1.0f, -1.0f};
        group.m_bbox.t = C3Vector{distance + 2.0f, 1.0f, 1.0f};
        group.m_distanceToCamera = distance;
    }

    /// A frame: its step (the def groups' level moves once a frame, lod/Draw.cpp), then the client's draw of the def
    /// group the placement has for `index` with its box `distance` yards away.
    const CMapObjGroup* DrawAt(CMapObj& root, Placement& p, uint32_t index, float distance)
    {
        wxl_modern_wmo::lod::TickStates(1.0f / 60.0f);
        PlaceAt(*p.def.m_defGroups.m_inline[index], distance);
        const CMapObjGroup* seen = kNotDrawn;
        wxl_modern_wmo::lod::DrawPicked(&root, index, &p.def.m_invMat, [](const wxl_modern_wmo::lod::Pick&) { return false; }, [&] { seen = root.m_mapObjGroupArray[index]; });
        g_slotsRestored &= root.m_mapObjGroupArray[index] == &p.base[index];
        return seen;
    }

    /// Stand-ins of the client's texture objects for the root's materials (once a group's Create set them): the test's
    /// LoadTexture gives numbers, and a level shown whose texture left the device names the file it misses
    /// (lod/Store.cpp TexturesLoaded, since 1a1cdc2), read from the object.
    CTexture g_standIns[16];
    void TexturesStoodIn(CMapObj& root)
    {
        uint32_t n = 0;
        for (int32_t m = 0; m < root.m_materialsCount; ++m)
            for (const int k : {2, 3})
                if (root.m_materialList[m].m_runTimeData[k] && n < std::size(g_standIns)) {
                    std::memset(&g_standIns[n], 0, sizeof g_standIns[n]);
                    std::snprintf(g_standIns[n].m_filename, sizeof g_standIns[n].m_filename, "world\\x\\stand_in_%u.blp", n);
                    root.m_materialList[m].m_runTimeData[k] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&g_standIns[n++]));
                }
    }

    // The device textures of the level's materials: none while `g_texturesLoading`.
    bool g_texturesLoading = false;
    void* __cdecl LevelGxTex(void* texture, int32_t, void*) { return g_texturesLoading ? nullptr : texture; }

    void CompleteRead()
    {
        reinterpret_cast<void(__cdecl*)(void*)>(g_levelAsync.m_userPostloadCallback)(g_levelAsync.m_userArg);
    }

    /// The draw at distance and up close: the level once ready, the nearest ready lower one (or the base) while it
    /// loads, the base for the placement the camera is in and in a debug render mode, an interior group without a file
    /// at its level not drawn, the slot back at the base on every path; no flip-flop at a threshold; a root without
    /// levels drawn exactly as without LOD.
    void LodDraw()
    {
        namespace lod = wxl_modern_wmo::lod;
        static const std::map<uint32_t, std::string> names = {{6100, "world\\wmo\\x\\far_000_lod1.wmo"},
                                                              {7100, "world\\wmo\\x\\far_000_lod2.wmo"},
                                                              {6201, "world\\wmo\\x\\other_001_lod1.wmo"}};
        g_lodNames = &names;
        g_levelFiles.clear();
        for (const auto& [id, name] : names)
            g_files.insert(name), g_levelFiles[name] = LevelFile(0, 0, false);
        LevelLayer();
        stock::Stub(off::TextureGetGxTex, reinterpret_cast<const void*>(&LevelGxTex));
        g_texturesLoading = false;
        lod::Configure(ModernWmoLodSettings{}, true);
        lod::Forget();

        // Group 0 exterior with levels 1 and 2; group 1 interior with no level file.
        Bytes rootFile = WithLevels(MakeNewerRoot(2), 0x10, 3, {5100, 5101, 6100, 0, 7100, 0}, false);
        static CMapObj root;
        std::memset(&root, 0, sizeof root);
        root.m_pWmoData = rootFile.data();
        root.m_wmoFileSize = static_cast<int32_t>(rootFile.size());
        std::strcpy(root.m_wmoName, "world\\wmo\\x\\far.wmo");
        InitList(root);
        native::CMapObj_Load(&root, nullptr);
        native::CMapObj_CreateMaterials(&root, nullptr);
        root.m_groupInfo[0].m_flags &= ~0x2000u;
        root.m_groupInfo[1].m_flags |= 0x2000u;
        Placement place(root);
        Placement* p = &place;
        const int liveBefore = groupheap::g_live;
        auto& mode = *reinterpret_cast<int32_t*>(off::CMapObj::s_renderMode);
        auto& viewer = *reinterpret_cast<CMapObjDef**>(off::CWorldScene::s_viewerMapObjDef);
        Check(mode == 5, "the client's render mode as its image starts it: 5, the default draw");
        viewer = nullptr;
        g_slotsRestored = true;
        ViewAtOrigin();
        // The client without shaders (CShaderEffect::s_enableShaders 0): no cross-fade, a level swapped at once and
        // kept down to the hysteresis below its start (wxl/lod/Blend.hpp Target, a level of no band); the fade's own steps are
        // the SDK's lod blend check's.
        auto& shaders = *reinterpret_cast<int32_t*>(off::CShaderEffect::s_enableShaders);
        const int32_t shadersBefore = shaders;
        shaders = 0;

        // The levels' starts for a group of radius 10 under the constants and the default settings (lod/Config.hpp); the
        // distances below are taken between them, away from the yards a level is asked ahead (kPreloadYards), so that
        // one level file is read at a time (the test's async object is one).
        const float s1 = lod::Start(lod::Current().thresholds, 1, 10.0f), s2 = lod::Start(lod::Current().thresholds, 2, 10.0f);
        const float nearYards = 0.3f * s1, at1 = s1 + 0.25f * (s2 - s1), at2 = 1.8f * s2;
        Check(s1 > lod::kPreloadYards && s2 > s1 && at1 + lod::kPreloadYards < s2 && nearYards + lod::kPreloadYards < s1,
              "the levels' starts leave room between them for one asking at a time");

        const CMapObjGroup* const base = &p->base[0];
        const CMapObjGroup* upCloseSeen = DrawAt(root, *p, 0, nearYards);
        const CMapObjGroup* asked = DrawAt(root, *p, 0, at1);
        CompleteRead();
        const lod::Level* found1 = lod::Find(&root, 0, 1);
        const CMapObjGroup* level1 = found1 ? found1->group : nullptr;
        Check(found1 != nullptr, "level 1 asked past its start");
        if (!found1) {
            shaders = shadersBefore;
            g_lodNames = nullptr;
            FileLayer();
            return;
        }
        {
            // A level file has no MOCV: the client's fill would give it black vertices under the unified path.
            bool neutral = level1 && level1->m_colorVertexList && level1->m_vertexListCount > 0;
            for (int32_t i = 0; neutral && i < level1->m_vertexListCount; ++i)
                neutral = level1->m_colorVertexList[i].r == 0x7F && level1->m_colorVertexList[i].g == 0x7F &&
                          level1->m_colorVertexList[i].b == 0x7F && level1->m_colorVertexList[i].a == 0xFF;
            Check(neutral, "a level group without MOCV is given the client's neutral vertex colour (not black), its own list");
        }
        g_texturesLoading = true;
        const CMapObjGroup* untextured = DrawAt(root, *p, 0, at1);
        g_texturesLoading = false;
        const CMapObjGroup* far1 = DrawAt(root, *p, 0, at1);
        Check(untextured == base && lod::Find(&root, 0, 1)->state == lod::LevelState::kReady && lod::Find(&root, 0, 1)->textured,
              "a level made while its textures load: the base drawn until they have device textures, then the level");
        // A texture of the level shown purged from the device since: the base drawn that frame, the missing file named
        // (read from the client's texture object, lod/Draw.cpp FileReady), the level again once it is back.
        TexturesStoodIn(root);   // the level group's Create gave its materials the test's numbered handles
        g_texturesLoading = true;
        const uint64_t missingBefore = lod::Draws().missingTexture;
        const CMapObjGroup* purged = DrawAt(root, *p, 0, at1);
        const bool missingNamed = lod::Draws().missingTexture == missingBefore + 1 && !lod::MissingTextures().empty() &&
                                  lod::MissingTextures().back().second.find("stand_in_") != std::string::npos;
        g_texturesLoading = false;
        const CMapObjGroup* restored = DrawAt(root, *p, 0, at1);
        Check(purged == base && missingNamed && restored == level1,
              "a texture of the level shown purged: the base that frame, the missing file named, then the level again");
        const CMapObjGroup* asked2 = DrawAt(root, *p, 0, at2);
        CompleteRead();
        const lod::Level* found2 = lod::Find(&root, 0, 2);
        const CMapObjGroup* level2 = found2 ? found2->group : nullptr;
        const CMapObjGroup* far2 = DrawAt(root, *p, 0, at2);
        Check(upCloseSeen == base && asked == base && level1 && far1 == level1 && asked2 == level1 && far2 == level2 && level2 && level2 != level1,
              "the trace: the base up close, the base while level 1 loads, level 1 past its start, level 1 while level 2 loads, level 2 past its");
        // The frame level 2 came in, level 1 was still held (the step holds what the level shown passes through, then
        // moves); the next frame gives it back.
        const CMapObjGroup* far2Next = DrawAt(root, *p, 0, at2);
        Check(far2Next == level2 && lod::Find(&root, 0, 1)->refs == 0 && level2 && lod::Find(&root, 0, 2)->refs == 1,
              "level 2 drawn: held once, level 1 given back the frame after");

        viewer = &p->def;
        const CMapObjGroup* inside = DrawAt(root, *p, 0, at2);
        viewer = nullptr;
        mode = 2;
        const CMapObjGroup* debug = DrawAt(root, *p, 0, at2);
        mode = 5;
        Check(inside == base && debug == base, "the placement the camera is in, and a debug render mode: the base");

        const CMapObjGroup* interiorNear = DrawAt(root, *p, 1, nearYards);
        const CMapObjGroup* interiorFar = DrawAt(root, *p, 1, at1);
        Check(interiorNear == &p->base[1] && interiorFar == kNotDrawn && lod::Draws().skipped == 1 && lod::Draws().rootsDropping == 1,
              "an interior group without a file at its level: the base up close, not drawn at distance (counted with its root)");

        // A threshold crossed back and forth: level 1 from past its start, the base only below 0.85 x the start (the
        // distances of the trace written for a start of 300: 255 the hysteresis' end).
        std::vector<int> trace;
        for (float d : {200.0f, 302.0f, 298.0f, 302.0f, 280.0f, 302.0f, 256.0f, 298.0f, 254.0f, 280.0f, 298.0f, 302.0f})
            trace.push_back(DrawAt(root, *p, 0, d * s1 / 300.0f) == base ? 0 : 1);
        Check(trace == std::vector<int>{0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 1}, "hysteresis: no flip-flop around a threshold");

        // A draw left by an exception: the base back in the slot all the same.
        lod::TickStates(1.0f / 60.0f);
        PlaceAt(p->groups[0], at2);
        try {
            lod::DrawPicked(&root, 0, &p->def.m_invMat, [](const lod::Pick&) { return false; }, [] { throw 1; });
        } catch (int) {
        }
        Check(g_slotsRestored && root.m_mapObjGroupArray[0] == base && root.m_mapObjGroupArray[1] == &p->base[1],
              "the slot back at the base after every draw, an exception's too");

        // A def group freed and another made at its address for another root's group: the old hold given back under
        // its own root and group, the new one taken, both counts exact; the free observed: its hold given back.
        Bytes otherFile = WithLevels(MakeNewerRoot(2), 0x10, 2, {5200, 5201, 0, 6201}, false);
        static CMapObj other;
        std::memset(&other, 0, sizeof other);
        other.m_pWmoData = otherFile.data();
        other.m_wmoFileSize = static_cast<int32_t>(otherFile.size());
        std::strcpy(other.m_wmoName, "world\\wmo\\x\\other.wmo");
        InitList(other);
        native::CMapObj_Load(&other, nullptr);
        native::CMapObj_CreateMaterials(&other, nullptr);
        other.m_groupInfo[1].m_flags &= ~0x2000u;
        // The first placement at level 2 a whole frame: level 1 held by no one before the second placement takes it.
        DrawAt(root, *p, 0, at2);
        DrawAt(root, *p, 0, at2);
        Placement reused(root);
        const CMapObjGroup* held = DrawAt(root, reused, 0, at1);
        const uint32_t heldRefs = lod::Find(&root, 0, 1)->refs;
        // The same def group object now the other root's group 1, where the client's def lists it.
        reused.def.m_owner = &other;
        reused.groups[0].m_groupNum = 1;
        reused.def.m_defGroups.m_inline[1] = &reused.groups[0];
        reused.def.m_defGroups.m_inline[0] = &reused.groups[1];
        reused.groups[1].m_groupNum = 0;
        other.m_mapObjGroupArray[1] = &reused.base[1];
        DrawAt(other, reused, 1, at1);
        CompleteRead();
        const CMapObjGroup* otherLevel = DrawAt(other, reused, 1, at1);
        const lod::Level* otherFound = lod::Find(&other, 1, 1);
        Check(held == level1 && heldRefs == 1 && lod::Find(&root, 0, 1)->refs == 0 && otherFound && otherFound->refs == 1 &&
                  otherLevel == otherFound->group && otherLevel,
              "a def group's address reused for another root's group: the old level given back, the new one held once");
        lod::ForgetDefGroup(&reused.groups[0]);
        Check(otherFound && lod::Find(&other, 1, 1)->refs == 0, "a def group freed: its hold given back");
        lod::ForgetRoot(&other);
        lod::ReleaseRoot(&other);
        bind::ReleaseRoot(&other);

        // Unseen a second: the holds given back; with the root, every level group freed.
        lod::TickStates(1.5f);
        Check(lod::Find(&root, 0, 1)->refs == 0 && lod::Find(&root, 0, 2)->refs == 0, "a placement unseen a second: its holds given back");
        lod::ForgetRoot(&root);
        lod::ReleaseRoot(&root);
        Check(lod::Now().live == 0 && groupheap::g_live == liveBefore, "the root freed: its level groups freed, no leak");
        bind::ReleaseRoot(&root);

        // A root without levels (a stock map's, a newer one without MOHD 0x10): the same trace with LOD on and off,
        // every draw at the base, nothing asked.
        Bytes plainFile = WithLevels(MakeNewerRoot(2), 0, 3, {5100, 5101, 6100, 0, 7100, 0}, false);
        static CMapObj plain, stockRoot;
        std::memset(&plain, 0, sizeof plain);
        plain.m_pWmoData = plainFile.data();
        plain.m_wmoFileSize = static_cast<int32_t>(plainFile.size());
        InitList(plain);
        native::CMapObj_Load(&plain, nullptr);
        std::memset(&stockRoot, 0, sizeof stockRoot);
        Placement onPlain(plain), onStock(stockRoot);
        auto run = [&](CMapObj& r, Placement& q) {
            std::vector<const CMapObjGroup*> out;
            for (uint32_t i = 0; i < 2; ++i)
                for (float d : {10.0f, 302.0f, 800.0f, 4000.0f, 200.0f})
                    out.push_back(DrawAt(r, q, i, d));
            return out;
        };
        lod::Forget();
        const auto plainOn = run(plain, onPlain), stockOn = run(stockRoot, onStock);
        const uint32_t asks = lod::Now().asked;
        lod::Configure(ModernWmoLodSettings{}, false);   // LOD off: its frame pass not installed
        const auto plainOff = run(plain, onPlain), stockOff = run(stockRoot, onStock);
        bool allBase = true;
        for (size_t i = 0; i < plainOn.size(); ++i)
            allBase &= plainOn[i] == &onPlain.base[i / 5] && stockOn[i] == &onStock.base[i / 5];
        Check(allBase && plainOn == plainOff && stockOn == stockOff && asks == 0 && g_slotsRestored,
              "roots without levels: every group drawn at its base, the same with LOD off, no level asked");
        lod::Configure(ModernWmoLodSettings{}, true);
        bind::ReleaseRoot(&plain);
        lod::Forget();
        shaders = shadersBefore;
        g_lodNames = nullptr;
        FileLayer();
        LodBases();
    }
