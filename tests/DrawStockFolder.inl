// SPDX-License-Identifier: GPL-3.0-or-later
// The draw test's pass over every stock group: Wow.exe's draws beside the natives and beside the same corrected in place,
// the outdoor gate.
// Part of DrawTest.cpp: inside its anonymous namespace, after its helpers.

    std::string Lower(std::string s)
    {
        for (char& c : s)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    }

    void StockFolder(const char* folder)
    {
        std::map<std::string, Loaded> objects;
        wxl::corpus::Walk(folder, [](const std::string& p) { return p.size() > 4 && p.compare(p.size() - 4, 4, ".wmo") == 0; },
            [&](const wxl::corpus::File& f) {
                if (f.bytes.size() < 16)
                    return;
                const std::string path = Lower(f.path);
                const uint32_t second = *reinterpret_cast<const uint32_t*>(f.bytes.data() + 12);
                if (second == Tag("MOHD"))
                    objects[path.substr(0, path.size() - 4)].root.assign(f.bytes.begin(), f.bytes.end());
                else if (second == Tag("MOGP") && path.size() > 8)
                    objects[path.substr(0, path.size() - 8)].groups.emplace_back(f.bytes.begin(), f.bytes.end());
            });
        static CMapObj root;
        static CMapObjGroup group;
        uint64_t groups = 0, gateSame = 0, reopen = 0, interiors = 0, drawsSame = 0, unifiedGroups = 0, unifiedSame = 0;
        for (auto& [name, o] : objects)
        {
            if (o.root.empty())
                continue;
            uint16_t rootFlags;
            std::memcpy(&rootFlags, &o.root[20 + 0x3C], 2);
            for (Bytes& g : o.groups)
            {
                Bytes rootFile = o.root;
                LoadPair(root, rootFile, group, g, 0);
                ++groups;
                const bool expected = FileReopens(g);
                reopen += expected;
                gateSame += GateAgrees(root, 0, expected);
                // The classic path's interior draw: groups with vertex colours of a root without the unified flag.
                if (!(rootFlags & 0x2) && group.m_colorVertexList)
                {
                    ++interiors;
                    drawsSame += DrawsAgree(root, group, g, 0, 2, 1) && DrawsAgree(root, group, g, 1, 0, 0);
                }
                // The unified draw: every group of a root with the unified flag.
                if (rootFlags & 0x2)
                {
                    ++unifiedGroups;
                    unifiedSame += UnifiedAgrees(root, group, g, 0, 2, 1) && UnifiedAgrees(root, group, g, 1, 0, 0);
                }
            }
        }
        std::printf("stock folder: %llu groups, %llu reopen the exterior, %llu classic interior groups drawn\n",
                    static_cast<unsigned long long>(groups), static_cast<unsigned long long>(reopen),
                    static_cast<unsigned long long>(interiors));
        Check(groups && gateSame == groups, "every stock group: the outdoor gate opens exactly where the 1.2 rule opens it");
        Check(interiors && drawsSame == interiors,
              "every classic stock interior group: InteriorRender corrected in place gives Wow.exe's draw calls, states and globals");
        std::printf("stock folder: %llu unified groups drawn\n", static_cast<unsigned long long>(unifiedGroups));
        Check(unifiedGroups && unifiedSame == unifiedGroups,
              "every unified stock group: the native UnifiedRender gives Wow.exe's draw calls, states and globals");
    }
