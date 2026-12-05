// SPDX-License-Identifier: GPL-3.0-or-later
// The draw test's made-up groups: the interior draw corrected in place and the unified draw beside Wow.exe's, the outdoor
// gate.
// Part of DrawTest.cpp: inside its anonymous namespace, after its helpers.

    /// The rule as the 1.2 module read it, here from a group file's MOGP header.
    bool FileReopens(const Bytes& file)
    {
        uint32_t flags;
        uint16_t trans;
        std::memcpy(&flags, &file[20 + 8], 4);
        std::memcpy(&trans, &file[20 + 0x28], 2);
        if (flags & 0x40)
            return true;
        if (!(flags & 0x2000))
            return false;
        return (flags & 0x20000000) || trans != 0;
    }

    struct Loaded
    {
        Bytes root;
        std::vector<Bytes> groups;
    };

    void InitList(CMapObj& root)
    {
        auto& list = root.m_mapObjGroupList;
        list.m_linkoffset = offsetof(CMapObjGroup, m_asyncLoadLink);
        list.m_terminator.m_prevLink = &list.m_terminator;
        list.m_terminator.m_next = reinterpret_cast<CMapObjGroup*>(reinterpret_cast<uintptr_t>(&list.m_terminator) | 1);
    }

    /// A root and one group through the natives, the group in the root's array at `index`.
    void LoadPair(CMapObj& root, Bytes& rootFile, CMapObjGroup& group, Bytes& groupFile, uint32_t index)
    {
        std::memset(&root, 0, sizeof root);
        root.m_pWmoData = rootFile.data();
        root.m_wmoFileSize = static_cast<int32_t>(rootFile.size());
        InitList(root);
        native::CMapObj_Load(&root, nullptr);
        native::CMapObj_CreateMaterials(&root, nullptr);
        root.m_isGroupLoaded = 1;
        std::memset(&group, 0, sizeof group);
        group.m_parent = &root;
        group.m_filePtr = groupFile.data();
        group.m_fileSize = static_cast<int32_t>(groupFile.size());
        root.m_mapObjGroupArray[index] = &group;
        native::CMapObjGroup_Create(&group, nullptr);
    }

    /// The gate over one loaded group: opened exactly when the rule says, the near band then set once.
    bool GateAgrees(CMapObj& root, uint32_t index, bool expected)
    {
        static CMapObjDef def;
        std::memset(&def, 0, sizeof def);
        def.m_owner = &root;
        auto& viewer = Global<TSBaseArray_unsignedint>(off::CWorldScene::s_viewerMapObjGroups);
        static unsigned int indices[1];
        indices[0] = index;
        viewer.m_count = 1, viewer.m_data = indices;
        auto* view = reinterpret_cast<float*>(off::CWorldScene::frustumPortalView);
        view[4] = -1.0f;
        auto& nearDepth = Global<float>(off::CWorldScene::s_occlusionNearDepth);
        nearDepth = 33.0f;
        const bool opened = bind::AfterViewerTraversal(&def, &viewer);
        bind::BeforeCullSortTable();
        const bool band = opened ? nearDepth == -10000.0f && view[4] == 0.0f && view[2] == 1.0f : nearDepth == 33.0f && view[4] == -1.0f;
        bind::BeforeCullSortTable();
        return opened == expected && band;
    }

    void MadeUp()
    {
        Bytes rootFile = MakeRoot(true, false, false, 1);
        static CMapObj root;
        static CMapObjGroup group;
        // Indoor (0x2000) with transition batches and vertex colours, on the classic path.
        Bytes groupFile = MakeBox(Layout::Client, 0x2000);
        LoadPair(root, rootFile, group, groupFile, 0);
        bool same = true;
        for (uint32_t index : {0u, 1u})
            for (int32_t lighting : {0, 2})
                for (int32_t shaders : {0, 1})
                    same = same && DrawsAgree(root, group, groupFile, index, lighting, shaders);
        Check(same, "CMapObj::InteriorRender corrected in place: Wow.exe's draw calls, render states and globals on a classic interior group "
                    "(lighting on and off, shaders on and off, both passes)");
        Check(GateAgrees(root, 0, true), "the outdoor gate opens from an indoor group with transition batches, its near band at -10000");
        Bytes exterior = MakeBox(Layout::Client, 0);
        std::memcpy(&exterior[20 + 8], "\x05\x00\x00\x00", 4);   // BSP and colours, neither indoor nor exterior-lit
        LoadPair(root, rootFile, group, exterior, 0);
        Check(GateAgrees(root, 0, false), "it stays closed for a group that is neither indoor nor exterior-lit");
    }

    /// The unified draw on made-up stock groups: Wow.exe's calls, states and globals.
    void MadeUpUnified()
    {
        Bytes rootFile = MakeRoot(true, false, false, 1);
        rootFile[20 + 0x3C] |= 0x2;
        static CMapObj root;
        static CMapObjGroup group;
        bool same = true;
        for (uint32_t extra : {0u, 0x2000u})
        {
            Bytes groupFile = MakeBox(Layout::Client, extra);
            LoadPair(root, rootFile, group, groupFile, 0);
            for (uint32_t index : {0u, 1u})
                for (int32_t lighting : {0, 2})
                    same = same && UnifiedAgrees(root, group, groupFile, index, lighting, 1);
            // With the client's shaders off, the second pass (the first's transparent batches inline the group's lighting in
            // Wow.exe, which the copy calls: equal effects, other calls).
            same = same && UnifiedAgrees(root, group, groupFile, 1, 0, 0);
        }
        Check(same, "CMapObj::UnifiedRender: Wow.exe's draw calls, render states and globals on stock groups, outdoor and "
                    "indoor (lighting on and off, both passes; with the client's shaders off, the second pass)");
    }

    /// A sub-chunk appended to a group file's MOGP (its last chunk).
    void AppendToMogp(Bytes& group, const char (&tag)[5], const Bytes& data)
    {
        Put(group, tag, data);
        uint32_t size;
        std::memcpy(&size, &group[16], 4);
        size += 8 + static_cast<uint32_t>(data.size());
        std::memcpy(&group[16], &size, 4);
    }

    /// The calls of one kind in the trace, in order.
    std::vector<std::vector<uintptr_t>> Calls(uintptr_t kind)
    {
        std::vector<std::vector<uintptr_t>> out;
        for (const auto& c : g_trace)
            if (!c.empty() && c[0] == kind)
                out.push_back(c);
        return out;
    }
