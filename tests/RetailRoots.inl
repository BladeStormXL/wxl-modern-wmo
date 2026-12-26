// SPDX-License-Identifier: GPL-3.0-or-later
// The retail corpus test's root pass: a root and its groups through the natives, their bounds and budget.
// Part of RetailCorpus.cpp: inside its anonymous namespace, after its helpers.

    struct Totals
    {
        uint64_t roots = 0, groupsAsked = 0, groupsMade = 0, groupsKeptEmpty = 0, groupsUnloaded = 0, outOfBounds = 0,
                 faults = 0, rays = 0, hits = 0;
        std::string firstOut, firstFault;
        wxl::corpus::Budget budget;
    };

    /// Whether [p, p + bytes) lies in [base, base + size), or p is null or the empty slot.
    bool Inside(const void* p, uint64_t bytes, const void* base, uint64_t size)
    {
        if (!p || p == bind::EmptySlot())
            return true;
        const auto at = reinterpret_cast<uintptr_t>(p), b = reinterpret_cast<uintptr_t>(base);
        return at >= b && at + bytes <= b + size;
    }

    bool RootInside(const CMapObj& r, const Bytes& f)
    {
        const void* b = f.data();
        const uint64_t n = f.size();
        return Inside(r.m_header, sizeof(SMOHeader), b, n) && Inside(r.m_textureNameList, r.m_texturesSize, b, n) &&
               Inside(r.m_materialList, 64ull * r.m_materialsCount, b, n) && Inside(r.m_groupNameList, r.m_groupNameSize, b, n) &&
               Inside(r.m_groupInfo, 32ull * r.m_groupInfoCount, b, n) && Inside(r.m_portalVertexList, 12ull * r.m_planeVertCount, b, n) &&
               Inside(r.m_portalList, 20ull * r.m_portalsCount, b, n) && Inside(r.m_portalRefList, 8ull * r.m_portalRefCount, b, n) &&
               Inside(r.m_visBlockVertList, 12ull * r.m_visBlockVertCount, b, n) && Inside(r.m_visBlockList, 4ull * r.m_visBlockCount, b, n) &&
               Inside(r.m_lightList, 48ull * r.m_ligtsCount, b, n) && Inside(r.m_doodadSetList, 32ull * r.m_doodadSetCount, b, n) &&
               Inside(r.m_doodadNameList, r.m_doodadNameSize, b, n) && Inside(r.m_doodadDefList, 40ull * r.m_doodadDefCount, b, n) &&
               Inside(r.m_fogList, 48ull * r.m_fogsCount, b, n) && Inside(r.m_convexVolumePlanes, 16ull * r.m_convexVolumePlaneCount, b, n);
    }

    bool GroupInside(const CMapObjGroup& g)
    {
        const void* b = g.m_filePtr;
        const uint64_t n = static_cast<uint64_t>(g.m_fileSize);
        const uint64_t liquidVerts = uint64_t(g.m_liquidVerts.x) * g.m_liquidVerts.y, tiles = uint64_t(g.m_liquidTiles.x) * g.m_liquidTiles.y;
        return Inside(g.m_polyList, 2ull * g.m_polyListSize, b, n) && Inside(g.m_indices, 2ull * g.m_indicesCount, b, n) &&
               Inside(g.m_vertexList, 12ull * g.m_vertexListCount, b, n) && Inside(g.m_normalList, 12ull * g.m_normalListCount, b, n) &&
               Inside(g.m_textureVertexList, 8ull * g.m_textureVertexListCount, b, n) &&
               Inside(g.m_textureVertexList2, 8ull * g.m_textureVertexList2Count, b, n) &&
               Inside(g.m_batchList, 24ull * g.m_batchListCount, b, n) && Inside(g.m_lightRefList, 2ull * g.m_lightRefListCount, b, n) &&
               Inside(g.m_doodadRefList, 2ull * g.m_doodadRefListCount, b, n) &&
               Inside(g.m_colorVertexList, 4ull * g.m_colorVertexListSize, b, n) &&
               Inside(g.m_colorVertexListExtra, 4ull * g.m_colorVertexListExtraSize, b, n) &&
               (!(g.m_flags & 0x1000) || (Inside(g.m_liquidVertexList, 8 * liquidVerts, b, n) && Inside(g.m_liquidTileList, tiles, b, n))) &&
               Inside(g.m_stripIndices, 2ull * g.m_stripIndexCount, b, n);
    }

    void InitList(CMapObj& root)
    {
        auto& list = root.m_mapObjGroupList;
        list.m_linkoffset = offsetof(CMapObjGroup, m_asyncLoadLink);
        list.m_terminator.m_prevLink = &list.m_terminator;
        list.m_terminator.m_next = reinterpret_cast<CMapObjGroup*>(reinterpret_cast<uintptr_t>(&list.m_terminator) | 1);
    }

    void ReadRoot(const std::string& path, Bytes& file, Totals& t)
    {
        static CMapObj root;
        std::memset(&root, 0, sizeof root);
        const std::string name = Canonical(path);
        if (name.size() >= sizeof root.m_wmoName)
            return;
        std::memcpy(root.m_wmoName, name.c_str(), name.size() + 1);
        root.m_pWmoData = file.data();
        root.m_wmoFileSize = static_cast<int32_t>(file.size());
        InitList(root);
        native::CMapObj_Load(&root, nullptr);
        native::CMapObj_CreateMaterials(&root, nullptr);
        ++t.roots;
        TallyLevels(root, bind::SideOf(&root));
        if (const bind::RootSide* made = bind::SideOf(&root); made && made->savedMaterials)
            for (uint32_t m = 0; m < made->materialCount; ++m)
                if (made->materials[m].shader < limits::kShaderIds)
                    ++g_shaders[made->materials[m].shader].materials;
        if (!RootInside(root, file) && t.outOfBounds++ == 0)
            t.firstOut = path;
        const bind::RootSide* side = bind::SideOf(&root);
        uint64_t groupFiles = 0, groupKept = 0;
        const uint32_t groups = root.m_groupInfoCount < 512 ? static_cast<uint32_t>(root.m_groupInfoCount) : 512;
        root.m_isGroupLoaded = 1;
        for (uint32_t i = 0; i < groups; ++i)
        {
            CMapObjGroup& g = g_groups[i];
            std::memset(&g, 0, sizeof g);
            root.m_mapObjGroupArray[i] = &g;
            ++t.groupsAsked;
            g_opened.clear();
            g_group.clear();
            native::CMapObj_ReadGroup(&root, nullptr, i, true);
            groupFiles += g_group.size();
            // Every group the client asks for ends loaded: made, or left out and kept empty (no loading barrier).
            if (!(g.m_unkLoadedFlag & 1))
            {
                ++t.groupsUnloaded;
                continue;
            }
            if (side && side->Refused(i))
            {
                ++t.groupsKeptEmpty;
                bool hit = false;
                ++t.rays;
                if (!Intersect(&root, i, {-1e4f, 0, 0}, {1e4f, 0, 0}, hit) || hit)
                    if (t.faults++ == 0)
                        t.firstFault = g_opened;
                continue;
            }
            ++t.groupsMade;
            groupKept += static_cast<uint64_t>(g.m_fileSize);
            if (!GroupInside(g) && t.outOfBounds++ == 0)
                t.firstOut = g_opened;
            // Its doodads as the client places them: each link the only one in a fresh list.
            static CMapObjDef def;
            static CMapObjDefGroup defGroup;
            std::memset(&def, 0, sizeof def);
            std::memset(&defGroup, 0, sizeof defGroup);
            auto& links = defGroup.m_doodadDefLinkList;
            links.m_linkoffset = offsetof(CMapBaseObjLink, m_refLink);
            links.m_terminator.m_prevLink = &links.m_terminator;
            links.m_terminator.m_next = reinterpret_cast<CMapBaseObjLink*>(reinterpret_cast<uintptr_t>(&links.m_terminator) | 1);
            for (uint32_t r = 0; r < static_cast<uint32_t>(g.m_doodadRefListCount); ++r)
            {
                CMapObjGroup one = g;
                one.m_doodadRefList = g.m_doodadRefList + r;
                one.m_doodadRefListCount = 1;
                links.m_terminator.m_prevLink = &links.m_terminator;
                links.m_terminator.m_next = reinterpret_cast<CMapBaseObjLink*>(reinterpret_cast<uintptr_t>(&links.m_terminator) | 1);
                native::CMapObj_CreateRefs(&root, &one, &def, &defGroup);
            }
            TallyShaders(root, g, side);
            if (bind::PolySize(&g) == wxl::formats::wmo::kWidePolySize)
                CheckWide(root, i, g_opened);
            CheckLiquid(root, i, g_opened);
            // Rays through the group's box on each axis: Wow.exe's BSP ray query over what the natives filled.
            const C3Vector lo = g.m_bbox.b, hi = g.m_bbox.t;
            const C3Vector mid{(lo.x + hi.x) / 2, (lo.y + hi.y) / 2, (lo.z + hi.z) / 2};
            const C3Vector ends[3][2] = {{{lo.x - 1, mid.y, mid.z}, {hi.x + 1, mid.y, mid.z}},
                                         {{mid.x, lo.y - 1, mid.z}, {mid.x, hi.y + 1, mid.z}},
                                         {{mid.x, mid.y, hi.z + 1}, {mid.x, mid.y, lo.z - 1}}};
            for (const auto& e : ends)
            {
                bool hit = false;
                ++t.rays;
                if (!Intersect(&root, i, e[0], e[1], hit))
                {
                    if (t.faults++ == 0)
                        t.firstFault = g_opened;
                    break;
                }
                t.hits += hit;
            }
        }
        BuildLevels(root, side);
        const uint64_t sideBytes = side ? bind::SideBytes(*side) : 0;
        t.budget.Add(path, file.size() + groupFiles, file.size() + groupKept + sideBytes, file.size() + groupFiles + sideBytes);
        for (uint32_t i = 0; i < groups; ++i)
        {
            bind::census::GroupFreed(&g_groups[i]);
            if (g_groups[i].m_filePtr)
                std::free(g_groups[i].m_filePtr);
        }
        bind::census::RootFreed(&root);
        bind::ReleaseRoot(&root);
    }
