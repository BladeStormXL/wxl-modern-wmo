// SPDX-License-Identifier: GPL-3.0-or-later
// The native test's counts of a map's map objects: roots and groups read from their files by the natives, whose
// materials the client's side writes over (shaders, runtime words), and the lines the log takes.
// Part of NativeStockTest.cpp: inside its anonymous namespace, after its helpers.

    /// A root file with the shader and the blend of its three materials set.
    Bytes WithMaterials(Bytes root, const uint32_t (&materials)[3][2])
    {
        for (size_t at = 0; at + 8 <= root.size();)
        {
            uint32_t head[2];
            std::memcpy(head, &root[at], 8);
            if (head[0] == Tag("MOMT"))
                for (size_t m = 0; m < 3; ++m)
                    std::memcpy(&root[at + 8 + 64 * m + 4], materials[m], 8);
            at += 8 + head[1];
        }
        return root;
    }

    /// A building read as the client reads it: its root, its materials, then each group.
    struct ReadBuilding
    {
        Bytes rootFile;
        std::vector<Bytes> groupFiles;
        CMapObj root{};
        CMapObjGroup groups[3]{};

        ReadBuilding(const char* name, Bytes file) : rootFile(std::move(file))
        {
            root.m_pWmoData = rootFile.data();
            root.m_wmoFileSize = static_cast<int32_t>(rootFile.size());
            std::strcpy(root.m_wmoName, name);
            InitList(root);
            native::CMapObj_Load(&root, nullptr);
            if (bind::SideOf(&root))
                native::CMapObj_CreateMaterials(&root, nullptr);
        }

        void Group(uint32_t i, Bytes file)
        {
            groupFiles.push_back(std::move(file));
            groups[i] = {};
            groups[i].m_parent = &root;
            groups[i].m_filePtr = groupFiles.back().data();
            groups[i].m_fileSize = static_cast<int32_t>(groupFiles.back().size());
            root.m_mapObjGroupArray[i] = &groups[i];
            native::CMapObjGroup_Create(&groups[i], nullptr);
        }

        void Free()
        {
            for (CMapObjGroup& group : groups)
                bind::census::GroupFreed(&group);
            bind::census::RootFreed(&root);
            bind::ReleaseRoot(&root);
        }
    };

    void MapCensus()
    {
        namespace census = bind::census;
        bind::SetNameSource(&FakeNames);
        bind::SetLiquidCheck(&AllLiquidsKnown);
        bind::ForgetFiles();
        census::MapLeft(0);
        Check(census::Lines(1, true).empty(), "a map without a map object: no line");
        const auto has = [](const std::vector<std::string>& lines, const char* text) {
            for (const std::string& line : lines)
                if (line.find(text) != std::string::npos)
                    return true;
            std::printf("     not there: %s\n", text);
            for (const std::string& line : lines)
                std::printf("     %s\n", line.c_str());
            return false;
        };

        // The fixture's newer batches name materials 0 and 2 by their wide id, 0 in the client's byte.
        auto whole = std::make_unique<ReadBuilding>("world\\whole.wmo", WithMaterials(MakeNewerRoot(3), {{13, 0}, {10, 2}, {7, 1}}));
        whole->Group(0, MakeBox(Layout::Newer));
        whole->Group(1, MakeBox(Layout::Newer));
        Check(whole->root.m_materialList[0].m_shader != 13 && whole->root.m_materialList[2].m_shader != 7,
              "the client's materials no longer have the file's shaders once a group is made");
        {
            const bind::LevelScope level(2);
            whole->Group(2, MakeBox(Layout::Client));
            Check(!level.Refusal(), "a far level's group of it made");
        }
        std::vector<std::string> lines = census::Lines(1, false);
        Check(has(lines, "map objects of map 1 (so far): 0.0 placed groups in view a frame, 0 at most (0 frames); 1 buildings; at once at most "
                         "1 roots, 3 groups (1 of far levels), 24 vertices, 108 indices; read in all 3 groups, 24 vertices, 108 indices"),
              "the buildings, groups, vertices and indices in memory");
        Check(has(lines, "shader: 7: 2, 13: 4; by its blend: opaque: 4, cut out: 2"),
              "the batches by the shader and the blend of the file, by their wide material");
        Check(has(lines, "0 of 1 buildings (0 of 3 groups)") && lines.size() == 3, "a material no batch names keeps nothing on the client's drawing");

        auto windows = std::make_unique<ReadBuilding>("world\\windows.wmo", WithMaterials(MakeNewerRoot(2), {{10, 0}, {0, 0}, {23, 3}}));
        windows->Group(0, MakeBox(Layout::Newer));
        auto later = std::make_unique<ReadBuilding>("world\\later.wmo", WithMaterials(MakeNewerRoot(2), {{0, 0}, {0, 0}, {25, 2}}));
        later->Group(0, MakeBox(Layout::Newer));
        auto modulated = std::make_unique<ReadBuilding>("world\\modulated.wmo", WithMaterials(MakeNewerRoot(2), {{4, 4}, {0, 0}, {4, 0}}));
        modulated->Group(0, MakeBox(Layout::Newer));
        auto own = std::make_unique<ReadBuilding>("world\\own.wmo", WithMaterials(MakeRoot(false, false, false, 2), {{0, 0}, {0, 0}, {0, 0}}));
        own->Group(0, MakeBox(Layout::Client));
        own->Group(1, MakeBox(Layout::Client));
        auto leaning = std::make_unique<ReadBuilding>("world\\leaning.wmo", WithMaterials(MakeNewerRoot(2), {{0, 0}, {0, 0}, {0, 0}}));
        leaning->Group(0, MakeBox(Layout::Newer));
        CMapObjDef def{};
        def.m_mat.a0 = def.m_mat.b1 = def.m_mat.c2 = 2.0f;
        census::Placed(&def, &whole->root);
        def.m_mat.c2 = 2.5f;
        census::Placed(&def, &leaning->root);
        lines = census::Lines(1, false);
        Check(has(lines, "5 of 6 buildings (6 of 9 groups)"), "the buildings the later client's programs do not draw whole");
        Check(has(lines, "a shader without a program (10, 14, 22, over 24): 2 (2 groups, 2 with such a batch, the first world\\windows.wmo)") &&
                  has(lines, "over 24: 1"),
              "by a shader without a program");
        Check(has(lines, "a blend without a program: 1 (1 groups, 1 with such a batch, the first world\\modulated.wmo)"), "by a blend without a program");
        Check(has(lines, "a blended batch: 2 (2 groups, 2 with such a batch, the first world\\windows.wmo)"), "by a blended batch");
        Check(has(lines, "a placement scaled unevenly: 1 (1 groups, the first world\\leaning.wmo)"),
              "by a placement whose scale is not the same on its axes, not by an even one");
        Check(has(lines, "a root of the client's own layout: 1 (2 groups, the first world\\own.wmo)"), "by a root of the client's own layout");

        // Freed and read again: the same building; what was in memory at once stays the most.
        whole->Free();
        auto again = std::make_unique<ReadBuilding>("world\\whole.wmo", WithMaterials(MakeNewerRoot(3), {{13, 0}, {10, 2}, {22, 1}}));
        again->Group(0, MakeBox(Layout::Newer));
        lines = census::Lines(1, false);
        Check(has(lines, "6 buildings; at once at most 6 roots, 9 groups (1 of far levels), 72 vertices, 324 indices; read in all 10 groups") &&
                  has(lines, "a shader without a program (10, 14, 22, over 24): 3 (5 groups, 3 with such a batch"),
              "a building freed and read again is counted once, with the most groups it had");

        // The groups in view: those of the world's pass alone, a line a minute at most.
        census::GroupInView();
        for (const uint32_t inView : {2u, 5u})
        {
            census::PassBegin();
            for (uint32_t i = 0; i < inView; ++i)
                census::GroupInView();
            Check(!census::PassEnd(1, 1000), "a pass within the minute writes nothing");
        }
        Check(has(census::Lines(1, false), "3.5 placed groups in view a frame, 5 at most (2 frames)"), "the placed groups in view, their mean and their most");
        census::PassBegin();
        const bool minute = census::PassEnd(1, 61000);
        census::PassBegin();
        Check(minute && !census::PassEnd(1, 120999), "the lines are written once a minute");
        census::PassBegin();
        Check(census::PassEnd(1, 121000), "and again a minute later");

        // The map left: the counts start again, whether what it held is freed after or stays.
        Check(has(census::Lines(1, true), "map objects of map 1 (left)"), "the lines of a map left");
        census::MapLeft(1);
        Check(census::Lines(2, false).empty(), "the next map starts from nothing");
        windows->Free(), later->Free(), modulated->Free(), own->Free(), leaning->Free();
        again->Group(1, MakeBox(Layout::Newer));
        Check(has(census::Lines(2, false), "1 buildings; at once at most 1 roots, 2 groups (0 of far levels), 16 vertices, 72 indices; read in all 1 groups"),
              "a root kept from the map before counts on the next with what it holds");
        again->Free();
        census::MapLeft(2);
        g_textures.clear();
        bind::SetNameSource(nullptr);
        bind::ForgetFiles();
    }
