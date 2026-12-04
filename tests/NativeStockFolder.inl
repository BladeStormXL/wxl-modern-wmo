// SPDX-License-Identifier: GPL-3.0-or-later
// The native test's pass over every stock file: Wow.exe's functions beside the natives.
// Part of NativeStockTest.cpp: inside its anonymous namespace, after its helpers.

    /// One stock group through Wow.exe's Create under its root: Wow.exe's ray and box queries give the same hits with
    /// Wow.exe's face readers and with the natives, digest cache off and on.
    uint64_t g_largeQueryGroups = 0;

    bool QueriesAgree(CMapObj& root, const Bytes& file)
    {
        Bytes copy = file;
        static CMapObjGroup group;
        std::memset(&group, 0, sizeof group);
        group.m_parent = &root;
        group.m_filePtr = copy.data();
        group.m_fileSize = static_cast<int32_t>(copy.size());
        InitList(root);
        root.m_mapObjGroupArray[0] = &group;
        root.m_isGroupLoaded = 1;
        reinterpret_cast<Create>(off::CMapObjGroup::Create)(&group, nullptr);
        if (!(group.m_unkLoadedFlag & 1))
            return true;
        // Passes: Wow.exe's readers, then the natives with the client's cap, then with LargeLeaves; each cache off and on.
        std::vector<polyq::Hit> rays[6];
        std::vector<uint16_t> boxes[6];
        bool ran = true;
        for (int pass = 0; pass < 6; ++pass)
        {
            polyq::UseNatives(pass >= 2);
            native::g_switches.largeLeaves = pass >= 4;
            polyq::UseDigestCache(pass & 1);
            ran = ran && polyq::AxisRays(&root, 0, rays[pass]) && polyq::BoxTris(&group, group.m_bbox, boxes[pass]);
        }
        native::g_switches.largeLeaves = true;
        polyq::UseNatives(false);
        polyq::UseDigestCache(false);
        // A query past the client's 8,192 test faces (here the box over the whole group): LargeLeaves tests every face,
        // the client's stops; the rest equal.
        const bool capped = rays[0] == rays[2] && rays[1] == rays[3] && boxes[0] == boxes[2] && boxes[1] == boxes[3];
        const bool raysLifted = rays[0] == rays[4] && rays[1] == rays[5];
        const bool past = boxes[0].size() == 0x2000 && boxes[4].size() > 0x2000 && boxes[5] == boxes[4] &&
                          std::includes(boxes[4].begin(), boxes[4].end(), boxes[0].begin(), boxes[0].end());
        g_largeQueryGroups += past;
        return ran && capped && raysLifted && (past || (boxes[0] == boxes[4] && boxes[1] == boxes[5]));
    }

    /// Every stock root and group: Wow.exe's Load, CreateMaterials, CreateDataPointers and Create beside the natives.
    void StockFolder(const char* folder)
    {
        std::map<std::string, Bytes> roots;
        std::map<std::string, std::vector<Bytes>> groups;
        wxl::corpus::Walk(folder, [](const std::string& p) { return p.size() > 4 && p.compare(p.size() - 4, 4, ".wmo") == 0; },
            [&](const wxl::corpus::File& f) {
                if (f.bytes.size() < 16)
                    return;
                const std::string path = Lower(f.path);
                Bytes bytes(f.bytes.begin(), f.bytes.end());
                const uint32_t second = *reinterpret_cast<const uint32_t*>(bytes.data() + 12);
                if (second == Tag("MOHD"))
                    roots[path.substr(0, path.size() - 4)] = std::move(bytes);
                else if (second == Tag("MOGP") && path.size() > 8)
                    groups[path.substr(0, path.size() - 8)].push_back(std::move(bytes));
            });
        static CMapObj a, b;
        uint64_t rootsSame = 0, read = 0, pointersSame = 0, createsSame = 0, queriesSame = 0;
        for (const auto& [name, file] : roots)
        {
            Bytes fa, fb;
            rootsSame += RootsAgree(file, a, b, fa, fb);
            const auto it = groups.find(name);
            if (it == groups.end())
                continue;
            for (const Bytes& g : it->second)
            {
                ++read;
                pointersSame += PointersAgree(g, &b);
                createsSame += CreatesAgree(g, b, fb);
                queriesSame += QueriesAgree(a, g);
            }
        }
        std::printf("stock folder: %zu roots, %llu groups\n", roots.size(), static_cast<unsigned long long>(read));
        Check(!roots.empty() && rootsSame == roots.size(), "every stock root: the native Load and CreateMaterials give Wow.exe's");
        Check(read && pointersSame == read, "every stock group: the native CreateDataPointers gives Wow.exe's");
        Check(read && createsSame == read, "every stock group: the native Create gives Wow.exe's group, root and textures");
        std::printf("stock folder: %llu groups whose box query reaches past the client's 8,192 test faces (all their faces with LargeLeaves)\n",
                    static_cast<unsigned long long>(g_largeQueryGroups));
        Check(read && queriesSame == read,
              "every stock group: Wow.exe's ray and box queries give the same hits through the native face readers, digest cache "
              "off and on, with the client's cap and with LargeLeaves (a box past 8,192 faces then finds them all)");
    }
