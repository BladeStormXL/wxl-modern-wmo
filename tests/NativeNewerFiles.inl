// SPDX-License-Identifier: GPL-3.0-or-later
// The native test's newer files: roots and groups by tag, Wow.exe's rays over them, the attenuation.
// Part of NativeStockTest.cpp: inside its anonymous namespace, after its helpers.

    void NewerFiles()
    {
        bind::SetNameSource(&FakeNames);
        g_files = {"world\\a.blp", "world\\b.blp", "world\\c.blp", "world\\d.blp", "world\\e.blp", "world\\doodad.m2",
                   "world\\new.m3", "world\\sky\\sky.m2"};
        Bytes rootFile = MakeNewerRoot(2);
        static CMapObj root;
        std::memset(&root, 0, sizeof root);
        root.m_pWmoData = rootFile.data();
        root.m_wmoFileSize = static_cast<int32_t>(rootFile.size());
        std::strcpy(root.m_wmoName, "world\\wmo\\x\\newer.wmo");
        InitList(root);
        native::CMapObj_Load(&root, nullptr);
        bind::RootSide* side = bind::SideOf(&root);
        const auto inFile = [&](const void* p) {
            const auto* b = static_cast<const uint8_t*>(p);
            return b == bind::EmptySlot() || (b >= rootFile.data() && b <= rootFile.data() + rootFile.size());
        };
        Check(side && side->textureIds && side->doodadIds && side->groupIdCount == 2 && side->groupIds[1] == 5001 &&
                  root.m_materialsCount == 3 && root.m_groupInfoCount == 2 && root.m_fogsCount == 1,
              "a newer root by tag: materials, groups, fogs found, its FileDataID tables kept beside it");
        Check(root.m_skybox && std::strcmp(root.m_skybox, "world\\sky\\sky.m2") == 0,
              "its skybox named by MOSI where the client's m_skybox points");
        Check(inFile(root.m_textureNameList) && root.m_texturesSize == 0 && root.m_visBlockVertCount == 0 &&
                  inFile(root.m_visBlockList) && root.m_doodadNameSize == 0 && inFile(root.m_portalList),
              "the chunks it lacks (MOTX, MOVV, MOVB, MODN) are empty slots, every slot inside its buffer");
        native::CMapObj_CreateMaterials(&root, nullptr);
        Check(side->materials[1].runtime[0] == 1004 && side->materials[1].runtime[1] == 1005 && side->materials[1].shader == 23,
              "CreateMaterials keeps the shader-23 runtime area and shader ids beside the root before the client writes there");
        g_textures.clear();
        for (uint8_t m = 0; m < 3; ++m)
            native::CMapObj_CreateMaterial(&root, nullptr, m);
        native::CMapObj_CreateMaterial(&root, nullptr, 7);
        const bool names = g_textures.size() == 3 && g_textures[0] == "world\\a.blp" && g_textures[1] == "world\\b.blp" &&
                           g_textures[2] == "createcrappygreentexture.blp";
        Check(names, "CreateMaterial names textures by FileDataID; one nothing names is the client's own placeholder");
        Check(root.m_materialList[1].m_shader == 0 && root.m_materialList[2].m_shader == 4 && bind::SideOf(&root)->materials[1].shader == 23,
              "shaders the client has no program for draw by their stock family's (23: diffuse; 7: env metal, without its "
              "second texture opaque, as the client demotes it), the file's id kept beside the root");

        // A group laid out as newer clients do.
        bind::SetLiquidCheck(&AllLiquidsKnown);
        Bytes groupFile = MakeBox(Layout::Newer);
        static CMapObjGroup group;
        std::memset(&group, 0, sizeof group);
        group.m_parent = &root;
        group.m_filePtr = groupFile.data();
        group.m_fileSize = static_cast<int32_t>(groupFile.size());
        root.m_mapObjGroupArray[0] = &group;
        const bind::Counts before = bind::GetCounts();
        native::CMapObjGroup_Create(&group, nullptr);
        const bind::Counts& after = bind::GetCounts();
        Check((group.m_unkLoadedFlag & 1) && group.m_batchListCount == 2 && group.m_vertexListCount == 8 &&
                  group.m_indicesCount == 36 && group.m_polyListSize == 12,
              "CMapObjGroup::Create by tag: batches before the vertices found, the group loaded");
        Check(!(group.m_flags & 0x4) && !(group.m_flags & 0x200) && !group.m_colorVertexList && !group.m_lightRefList &&
                  after.flagsCleared == before.flagsCleared + 2,
              "flags without their chunk (MOCV, MOLR beside an MNLR) cleared in the client's field and counted");
        Check((group.m_unkLoadedFlag & 2) != 0, "no portal attenuation for a group without vertex colours");
        Check(after.wideBatches == before.wideBatches + 2 && native::BatchMaterial(group.m_batchList[1], &root) == 2 &&
                  !native::CMapObj_CullBatch(&group.m_batchList[0]) && !native::CMapObj_CullBatch(&group.m_batchList[1]),
              "each batch's material by its wide id, and no box cull for a batch that ships none");
        SMOBatch past{};
        past.m_flags = 2, past.m_tz = 700, past.m_texture = 9;
        SMOBatch byte{};
        byte.m_texture = 2;
        Check(native::BatchMaterial(past, &root) == 0 && native::BatchMaterial(byte, &root) == 2,
              "a wide id past the root's materials reads the first; the client's byte stays its own");
        CImVector color{};
        uint8_t flag = 1;
        root.m_argbColor = {1, 2, 3, 4};
        Check(native::CMapObjGroup_QueryLighting(&group, nullptr, {0, 0, 0}, 3, &color, &flag) && !flag &&
                  std::memcmp(&color, &root.m_argbColor, 4) == 0,
              "QueryLighting on a group without vertex colours: the root's ambient colour, nothing read past null");

        // Wow.exe's own BSP ray path over what the natives filled.
        root.m_isGroupLoaded = 1;
        Check(RaysHit(&root, 0), "Wow.exe's BSP ray query over a newer group: every ray hits a face, no fault");

        // Its doodads, by MODI: one placed (MODD's colour as it is), one absent and one M3 skipped.
        static CMapObjDef def;
        static CMapObjDefGroup defGroup;
        std::memset(&def, 0, sizeof def);
        std::memset(&defGroup, 0, sizeof defGroup);
        auto& links = defGroup.m_doodadDefLinkList;
        links.m_linkoffset = offsetof(CMapBaseObjLink, m_refLink);
        links.m_terminator.m_prevLink = &links.m_terminator;
        links.m_terminator.m_next = reinterpret_cast<CMapBaseObjLink*>(reinterpret_cast<uintptr_t>(&links.m_terminator) | 1);
        g_placed.clear();
        const bind::Counts was = bind::GetCounts();
        native::CMapObj_CreateRefs(&root, &group, &def, &defGroup);
        const bind::Counts& now = bind::GetCounts();
        Check(group.m_doodadRefListCount == 3 && g_placed.size() == 1 && g_placed[0].name == "world\\doodad.m2" &&
                  g_placed[0].color.b == 200 && g_placed[0].color.g == 100 && g_placed[0].color.r == 50 && g_placed[0].color.a == 255,
              "CreateRefs: a doodad named by MODI placed, MODD's colour given as it is");
        Check(now.doodadsAbsent == was.doodadsAbsent + 1 && now.doodadsNoReader == was.doodadsNoReader + 1 &&
                  now.doodadsPlaced == was.doodadsPlaced + 1,
              "a doodad file not in the archives and an M3 model skipped, each counted");
        root.m_argbColor = {};
        bind::ApplyGlobalAmbient(&root);
        uint32_t ambient;
        std::memcpy(&ambient, &root.m_argbColor, 4);
        Check(ambient == 0x11223344, "the root's ambient colour: MAVG's entry of the default doodad set");
        {
            // Without MAVG, the first ambient volume's colour (MAVD).
            Bytes volumes = rootFile;
            for (size_t at = 12; at + 8 <= volumes.size();)
            {
                uint32_t tag, size;
                std::memcpy(&tag, &volumes[at], 4), std::memcpy(&size, &volumes[at + 4], 4);
                if (tag == Tag("MAVG"))
                    std::memcpy(&volumes[at], "DVAM", 4);
                at += 8 + size;
            }
            static CMapObj other;
            std::memset(&other, 0, sizeof other);
            other.m_pWmoData = volumes.data();
            other.m_wmoFileSize = static_cast<int32_t>(volumes.size());
            std::strcpy(other.m_wmoName, "world\\wmo\\x\\volumes.wmo");
            InitList(other);
            native::CMapObj_Load(&other, nullptr);
            bind::ApplyGlobalAmbient(&other);
            std::memcpy(&ambient, &other.m_argbColor, 4);
            Check(ambient == 0x55667788, "without MAVG, the root's ambient colour is its first ambient volume's (MAVD)");
            bind::ReleaseRoot(&other);
        }

        // Groups the client cannot read safely yet are left out, their buffer freed, never asked again, kept loaded and
        // empty: no batch, an empty BSP tree that Wow.exe's ray query walks without a hit, unreachable.
        struct Case { Bytes file; uint32_t bind::Counts::*count; const char* what; };
        const Case cases[] = {
            {Swap(groupFile, "MOPY", "MPY2"), &bind::Counts::widePolys, "MPY2 polys"},
            {Swap(groupFile, "MOVI", "MOVX"), &bind::Counts::wideIndices, "MOVX indices"},
            {Swap(groupFile, "MOBN", "MZZZ"), &bind::Counts::noBsp, "no BSP"},
        };
        native::g_switches.widePolys = false;   // MPY2 left out as the setting WidePolys off leaves it
        for (const Case& c : cases)
        {
            auto* copy = static_cast<uint8_t*>(std::malloc(c.file.size()));
            std::memcpy(copy, c.file.data(), c.file.size());
            static CMapObjGroup refused;
            std::memset(&refused, 0, sizeof refused);
            refused.m_parent = &root;
            refused.m_filePtr = copy;
            refused.m_fileSize = static_cast<int32_t>(c.file.size());
            root.m_mapObjGroupArray[1] = &refused;
            const uint32_t was = bind::GetCounts().*c.count, freed = g_freed;
            native::CMapObjGroup_Create(&refused, nullptr);
            bool hit = true;
            float t;
            int32_t face;
            const bool walked = Intersect(&root, 1, {-10, 0, 0}, {10, 0, 0}, hit, t, face);
            std::string what = std::string("a group with ") + c.what + ": left out, buffer freed, never read again, loaded and empty";
            Check(bind::GetCounts().*c.count == was + 1 && g_freed == freed + 1 && !refused.m_filePtr &&
                      (refused.m_unkLoadedFlag & 1) && refused.m_batchListCount == 0 && refused.m_vertexListCount == 0 &&
                      refused.m_doodadRefListCount == 0 && (refused.m_flags & 0x80) && refused.m_cAaBspNodePtr1.m_nNodes == 1 &&
                      walked && !hit && side->Refused(1),
                  what.c_str());
            side->refused[0] = 0;
        }
        native::g_switches.widePolys = true;

        // ReadGroup: the group's GFID name; the client's pattern for an id nothing names; an absent file left out once.
        static CMapObjGroup g0, g1;
        std::memset(&g0, 0, sizeof g0);
        std::memset(&g1, 0, sizeof g1);
        root.m_mapObjGroupArray[0] = &g0, root.m_mapObjGroupArray[1] = &g1;
        g_files.insert("world\\wmo\\x\\byid_000.wmo");
        g_opened.clear();
        native::CMapObj_ReadGroup(&root, nullptr, 0, false);
        const bool byId = g_opened == "world\\wmo\\x\\byid_000.wmo" && g0.m_asyncObjPtr == &g_async && g0.m_parent == &root;
        g_opened.clear();
        native::CMapObj_ReadGroup(&root, nullptr, 1, false);
        const bool absent = g_opened.empty() && side->Refused(1) && (g1.m_unkLoadedFlag & 1) && g1.m_batchListCount == 0;
        const uint32_t absentCount = bind::GetCounts().absentGroups;
        native::CMapObj_ReadGroup(&root, nullptr, 1, false);
        g_files.insert("world\\wmo\\x\\newer_001.wmo");
        bind::ForgetFiles();
        side->refused[0] = 0;
        InitList(root);
        std::memset(&g1, 0, sizeof g1);
        native::CMapObj_ReadGroup(&root, nullptr, 1, false);
        const bool pattern = g_opened == "world\\wmo\\x\\newer_001.wmo";
        Check(byId && absent && bind::GetCounts().absentGroups == absentCount && pattern,
              "ReadGroup: the GFID name, an absent group left out once (loaded and empty), the client's own name when no GFID name is there");
        bind::ReleaseRoot(&root);
        Check(!bind::SideOf(&root) && bind::LiveRoots() == 0, "a root's side goes with it");
    }

    /// The box in the client's layout: Wow.exe's Create and the native one give Wow.exe's ray query the same hits.
    void RaysAgree()
    {
        Bytes rootFile = MakeRoot(true, false, false, 1);
        static CMapObj ra, rb;
        Bytes fra = rootFile, frb = rootFile, ga = MakeBox(Layout::Client), gb = ga;
        static CMapObjGroup a, b;
        for (auto [r, f, g, file] : {std::tuple{&ra, &fra, &a, &ga}, std::tuple{&rb, &frb, &b, &gb}})
        {
            std::memset(r, 0, sizeof *r);
            r->m_pWmoData = f->data();
            r->m_wmoFileSize = static_cast<int32_t>(f->size());
            std::memset(g, 0, sizeof *g);
            g->m_parent = r;
            g->m_filePtr = file->data();
            g->m_fileSize = static_cast<int32_t>(file->size());
            r->m_mapObjGroupArray[0] = g;
            r->m_isGroupLoaded = 1;
            InitList(*r);
        }
        reinterpret_cast<Load>(off::CMapObj::Load)(&ra, nullptr);
        reinterpret_cast<Load>(off::CMapObj::CreateMaterials)(&ra, nullptr);
        reinterpret_cast<Create>(off::CMapObjGroup::Create)(&a, nullptr);
        native::CMapObj_Load(&rb, nullptr);
        native::CMapObj_CreateMaterials(&rb, nullptr);
        native::CMapObjGroup_Create(&b, nullptr);
        std::vector<std::tuple<bool, float, int32_t>> ha, hb;
        const bool okA = RaysHit(&ra, 0, &ha), okB = RaysHit(&rb, 0, &hb);
        Check(okA && okB && ha == hb, "Wow.exe's BSP ray query: the same hits over Wow.exe's group and the native one");
    }

    /// The portal attenuation of a group's transparent vertices: the native one gives Wow.exe's colours exactly.
    void Attenuation()
    {
        static CMapObj root;
        std::memset(&root, 0, sizeof root);
        Bytes rf = MakeRoot(true, false, false, 2);
        root.m_pWmoData = rf.data();
        root.m_wmoFileSize = static_cast<int32_t>(rf.size());
        native::CMapObj_Load(&root, nullptr);
        const float verts[4][3] = {{0, -1, -1}, {0, 1, -1}, {0, 1, 1}, {0, -1, 1}};
        std::memcpy(root.m_portalVertexList, verts, sizeof verts);
        root.m_portalList[0].m_startVertex = 0;
        root.m_portalList[0].m_count = 4;
        root.m_portalList[0].m_plane.n = {1, 0, 0};
        root.m_portalList[0].m_plane.d = 0;
        root.m_portalRefList[0].m_portalIndex = 0;
        root.m_portalRefList[0].m_groupIndex = 1;
        root.m_portalRefList[0].m_side = 1;
        bool same = true;
        size_t bytes = 0;
        for (uint32_t exterior : {0x8u, 0x0u})
            for (float y : {0.25f, 3.0f})
            {
                root.m_groupInfo[1].m_flags = exterior;
                std::vector<C3Vector> points;
                for (int i = 0; i < 64; ++i)
                    points.push_back({static_cast<float>(i) * 0.137f - 4.5f, static_cast<float>(i % 7) * 0.31f - y, 0.25f + 0.01f * i});
                Bytes ca = Fill(4 * points.size(), 17), cb = ca;
                SMOBatch batch{};
                batch.m_vertexEnd = static_cast<uint16_t>(points.size() - 1);
                static CMapObjGroup a, b;
                for (CMapObjGroup* g : {&a, &b})
                {
                    std::memset(g, 0, sizeof *g);
                    g->m_transparencyBatchesCount = 1;
                    g->m_batchList = &batch;
                    g->m_vertexList = points.data();
                    g->m_portalCount = 1;
                }
                a.m_colorVertexList = reinterpret_cast<CImVector*>(ca.data());
                b.m_colorVertexList = reinterpret_cast<CImVector*>(cb.data());
                reinterpret_cast<CMapObjGroup*(__fastcall*)(CMapObj*, void*, CMapObjGroup*)>(off::CMapObj::AttenTransVerts)(&root, nullptr, &a);
                native::CMapObj_AttenTransVerts(&root, nullptr, &b);
                same = same && ca == cb && a.m_unkLoadedFlag == b.m_unkLoadedFlag;
                bytes += ca.size();
            }
        std::string what = "CMapObj::AttenTransVerts: Wow.exe's colours bit for bit through a portal (" + std::to_string(bytes) +
                           " colour bytes, exterior and interior neighbours)";
        Check(same, what.c_str());
    }
