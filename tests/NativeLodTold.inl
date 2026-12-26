// SPDX-License-Identifier: GPL-3.0-or-later
// The native test's LOD as a renderer of wxl.gxbuilding is told of it: the group a draw picks, not the one at the root's index,
// picked once for the list and the draw. Part of NativeStockTest.cpp, after NativeLodDraw.inl.

    /// The reads asked at once and not completed yet, each with an object of its own.
    std::vector<std::unique_ptr<CAsyncObject>> g_reads;
    CAsyncObject* __cdecl ReadAlloc() { return g_reads.emplace_back(std::make_unique<CAsyncObject>()).get(); }

    /// Far levels their load refuses: the finer one goes on being drawn, seen for the first time from far away or not.
    void LodRefused()
    {
        namespace lod = wxl_modern_wmo::lod;
        static const std::map<uint32_t, std::string> names = {{6600, "world\\wmo\\x\\refused_000_lod1.wmo"}, {6700, "world\\wmo\\x\\refused_000_lod2.wmo"}};
        g_lodNames = &names;
        LevelLayer();
        stock::Stub(off::AsyncFileReadAllocObject, reinterpret_cast<const void*>(&ReadAlloc));
        stock::Stub(off::TextureGetGxTex, reinterpret_cast<const void*>(&LevelGxTex));
        lod::Configure(ModernWmoLodSettings{}, true);
        Bytes rootFile = WithLevels(MakeNewerRoot(2), 0x10, 3, {5600, 5601, 6600, 0, 6700, 0}, false);
        auto& shaders = *reinterpret_cast<int32_t*>(off::CShaderEffect::s_enableShaders);
        const int32_t shadersBefore = shaders;
        *reinterpret_cast<CMapObjDef**>(off::CWorldScene::s_viewerMapObjDef) = nullptr;
        ViewAtOrigin();
        for (const bool first : {false, true})        // whether the first level can be drawn
            for (const bool fades : {false, true})
            {
                shaders = fades;
                g_levelFiles.clear();
                g_files.insert(names.at(6600)), g_levelFiles[names.at(6600)] = LevelFile(0, 0, !first);
                g_files.insert(names.at(6700)), g_levelFiles[names.at(6700)] = LevelFile(0, 0, true);
                lod::Forget();
                static CMapObj root;
                std::memset(&root, 0, sizeof root);
                Bytes bytes = rootFile;
                root.m_pWmoData = bytes.data();
                root.m_wmoFileSize = static_cast<int32_t>(bytes.size());
                std::strcpy(root.m_wmoName, "world\\wmo\\x\\refused.wmo");
                InitList(root);
                native::CMapObj_Load(&root, nullptr);
                native::CMapObj_CreateMaterials(&root, nullptr);
                root.m_groupInfo[0].m_flags &= ~0x2000u;
                Placement place(root);
                g_slotsRestored = true;
                const float far1 = 1.2f * lod::Start(lod::Current().thresholds, 1, 10.0f), far2 = 1.2f * lod::Start(lod::Current().thresholds, 2, 10.0f);
                const auto at = [&](float distance) {
                    bool hole = false;
                    const CMapObjGroup* drawn = nullptr;
                    for (int i = 0; i < 240; ++i)
                    {
                        drawn = DrawAt(root, place, 0, distance);
                        hole |= drawn == kNotDrawn;
                        for (const auto& read : g_reads)
                            reinterpret_cast<void(__cdecl*)(void*)>(read->m_userPostloadCallback)(read->m_userArg);
                        g_reads.clear();
                    }
                    return hole ? kNotDrawn : drawn;
                };
                const CMapObjGroup* const farthest = at(far2);   // first seen from there
                const CMapObjGroup* const nearer = at(far1);
                const CMapObjGroup* const again = at(far2);
                const lod::Level *one = lod::Find(&root, 0, 1), *two = lod::Find(&root, 0, 2);
                const CMapObjGroup* const expected = first && one ? one->group : &place.base[0];
                Check(two && two->state == lod::LevelState::kNotDrawable && nearer == expected && again == expected &&
                          farthest == expected && g_slotsRestored,
                      first ? "a second level refused by its load: the first goes on being drawn" : "both levels refused by their load: the base goes on being drawn");
                lod::ForgetRoot(&root);
                lod::ReleaseRoot(&root);
                bind::ReleaseRoot(&root);
            }
        lod::Forget();
        shaders = shadersBefore;
        g_lodNames = nullptr;
        FileLayer();
    }

    void LodTold()
    {
        namespace lod = wxl_modern_wmo::lod;
        namespace building = wxl_modern_wmo::building;
        namespace r = building_renderer;
        static const std::map<uint32_t, std::string> names = {{6500, "world\\wmo\\x\\told_000_lod1.wmo"}};
        g_lodNames = &names;
        g_levelFiles.clear();
        g_files.insert(names.at(6500)), g_levelFiles[names.at(6500)] = LevelFile(0, 0, false);
        LevelLayer();
        stock::Stub(off::TextureGetGxTex, reinterpret_cast<const void*>(&LevelGxTex));
        lod::Configure(ModernWmoLodSettings{}, true);
        lod::Forget();
        lod::ResetDraws();
        static ModernWmoDiagnosticsSettings settings;
        settings.BuildingsByRenderer = true;
        wxl_modern_wmo::draw::Follow(nullptr, &settings);
        building::g_sources = {&r::Service, [](WXL_LightState&) { return false; }, [] { return true; }};
        building::Start();
        r::Reset();

        Bytes rootFile = WithLevels(MakeNewerRoot(2), 0x10, 2, {5500, 5501, 6500, 0}, false);
        static CMapObj root;
        std::memset(&root, 0, sizeof root);
        root.m_pWmoData = rootFile.data();
        root.m_wmoFileSize = static_cast<int32_t>(rootFile.size());
        std::strcpy(root.m_wmoName, "world\\wmo\\x\\told.wmo");
        InitList(root);
        native::CMapObj_Load(&root, nullptr);
        native::CMapObj_CreateMaterials(&root, nullptr);
        root.m_groupInfo[0].m_flags &= ~0x2000u, root.m_groupInfo[1].m_flags |= 0x2000u;
        Placement place(root);
        const float matrix[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 5, 6, 7, 1};
        std::memcpy(&place.def.m_mat, matrix, sizeof matrix);
        place.def.m_owner = &root;
        // The base read as the client reads it: its box's file, a file of its own.
        Bytes baseFile = MakeBox(Layout::Newer);
        CMapObjGroup& base = place.base[0];
        base.m_parent = &root, base.m_filePtr = baseFile.data(), base.m_fileSize = static_cast<int32_t>(baseFile.size());
        native::CMapObjGroup_Create(&base, nullptr);

        // The client's list: the first def group, its parent link naming the placement.
        static CMapBaseObjLink link;
        std::memset(&link, 0, sizeof link);
        link.m_ref = &place.def;
        *(reinterpret_cast<CMapBaseObjLink**>(&place.groups[0].m_parentLinkList) + 2) = &link;
        struct { ptrdiff_t link; uintptr_t previous, first; } list = {offsetof(CMapObjDefGroup, m_sortTableLink), 1, reinterpret_cast<uintptr_t>(&place.groups[0])};
        place.groups[0].m_sortTableLink.m_next = reinterpret_cast<CMapObjDefGroup*>(1);
        std::memcpy(reinterpret_cast<void*>(off::CWorldScene::s_sortedMapObjDefGroups), &list, sizeof list);
        *reinterpret_cast<uint32_t*>(off::CWorld::enables) |= 0x100;
        *reinterpret_cast<CMapObjDef**>(off::CWorldScene::s_viewerMapObjDef) = nullptr;
        ViewAtOrigin();
        auto& shaders = *reinterpret_cast<int32_t*>(off::CShaderEffect::s_enableShaders);
        const int32_t shadersBefore = shaders;
        shaders = 0;   // no cross-fade

        const auto frame = [&](float distance) {
            r::NewFrame(), r::g_calls.clear();
            lod::TickStates(1.0f / 60.0f);
            PlaceAt(place.groups[0], distance);
            building::PassBegin();
            const CMapObjGroup* drawn = kNotDrawn;
            lod::DrawPicked(&root, 0, &place.def.m_invMat, [&] { drawn = root.m_mapObjGroupArray[0]; });
            building::PassEnd();
            return drawn;
        };
        const float away = 1.2f * lod::Start(lod::Current().thresholds, 1, 10.0f);
        const CMapObjGroup* const nearDrawn = frame(1.0f);
        const uint32_t nearTold = r::g_frames.back().visible.empty() ? ~0u : r::g_frames.back().visible[0].group;
        frame(away);
        CompleteRead();
        const uint64_t before = lod::Draws().base + lod::Draws().levels[1];
        const CMapObjGroup* const farDrawn = frame(away);
        const uint32_t farTold = r::g_frames.back().visible.empty() ? ~0u : r::g_frames.back().visible[0].group;
        const uint32_t levelFlags = r::g_groups.count(farTold) ? r::g_groups[farTold].told.flags : 0;
        Check(nearDrawn == &base && farDrawn != &base && farDrawn != kNotDrawn && nearTold != ~0u && farTold != ~0u && nearTold != farTold && (levelFlags & 0x400) &&
                  root.m_mapObjGroupArray[0] == &base,
              "16: a renderer is told the level the client draws, a group of its own, not the one at the root's index");
        Check(lod::Draws().base + lod::Draws().levels[1] == before + 1, "the level is chosen once a frame, for the list and for the draw");
        Check(r::g_groups[farTold].told.colourCount == 0 && farDrawn->m_colorVertexList, "2: a level without colours is told without, not with the neutral ones made for the client");
        // In a cross-fade the renderer draws the level with most of the pixels, whole; the client's draw makes both of its halves,
        // and is left out. The second group is a room without a file at its level: it fades to nothing.
        Bytes roomFile = MakeBox(Layout::Newer);
        CMapObjGroup& room = place.base[1];
        room.m_parent = &root, room.m_filePtr = roomFile.data(), room.m_fileSize = static_cast<int32_t>(roomFile.size());
        native::CMapObjGroup_Create(&room, nullptr);
        *(reinterpret_cast<CMapBaseObjLink**>(&place.groups[1].m_parentLinkList) + 2) = &link;
        place.groups[0].m_sortTableLink.m_next = &place.groups[1];
        place.groups[1].m_sortTableLink.m_next = reinterpret_cast<CMapObjDefGroup*>(1);
        shaders = 1;
        building::Allow(true);
        const float start = lod::Start(lod::Current().thresholds, 1, 10.0f);
        const float width = std::min(std::max(lod::Current().bandYards, lod::Current().bandShare * start), start);
        bool left[2] = {};
        lod::Pick picks[2];
        // The level moves at its pace: a second of frames at one distance.
        const auto fade = [&](float share, bool ready) {
            for (int i = 0; i < 60; ++i)
            {
                r::NewFrame();
                r::g_ready.clear();
                if (ready)
                    for (const auto& [number, group] : r::g_groups)
                        r::g_ready.insert(number);
                lod::TickStates(1.0f / 60.0f);
                PlaceAt(place.groups[0], start - width * (1.0f - share)), PlaceAt(place.groups[1], start - width * (1.0f - share));
                building::PassBegin();
                for (uint32_t k = 0; k < 2; ++k)
                    left[k] = building::DrawnByRenderer(&place.def.m_invMat, k), picks[k] = lod::PickAhead(&root, k, &place.def.m_invMat);
                building::PassEnd();
            }
            return r::g_frames.back().visible;
        };
        const auto drawn = [] { return r::g_frames.back().told.drawCount; };
        auto told = fade(0.75f, false);
        Check(picks[0].fading && picks[1].fading && picks[1].enterEmpty && !left[0] && !left[1] && told.size() == 1 && told[0].group == farTold && drawn() == 0,
              "a fade not begun with the renderer is the client's, both levels, one to nothing too");
        told = fade(0.75f, true);
        Check(left[0] && left[1] && told.size() == 1 && told[0].group == farTold && drawn() == 1,
              "in a fade the level with most of the pixels is the renderer's whole, both halves are left out, those of a fade to nothing too");
        told = fade(0.25f, true);
        Check(picks[0].fading && left[0] && left[1] && told.size() == 2 && told[0].group == nearTold && drawn() == 2, "and the other level once it has most of them");
        CHECK(building::Now().astray == 0 && r::g_invalid == 0);
        building::Allow(false);
        shaders = 0;
        place.groups[0].m_sortTableLink.m_next = reinterpret_cast<CMapObjDefGroup*>(1);
        building::GroupFreed(&room);

        lod::TickStates(1.5f);
        building::GroupFreed(farDrawn);   // CMap::FreeMapObjGroup observed (native/Install.cpp)
        lod::ForgetRoot(&root);
        lod::ReleaseRoot(&root);
        frame(1.0f);
        Check(r::g_groups.count(farTold) == 0 && r::g_groups.count(nearTold) == 1, "a level freed is gone for the renderer, the base stays");
        building::PlaceFreed(&place.def);
        building::GroupFreed(&base);
        building::RootFreed(&root);
        settings.BuildingsByRenderer = false;
        r::NewFrame();
        building::PassBegin();
        building::PassEnd();
        bind::ReleaseRoot(&root);
        lod::Forget();
        shaders = shadersBefore;
        g_lodNames = nullptr;
        FileLayer();
    }
