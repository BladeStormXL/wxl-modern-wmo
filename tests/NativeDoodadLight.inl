// SPDX-License-Identifier: GPL-3.0-or-later
// The native test's doodad light (DoodadLighting): the newer clients' formula by flag case, and through the native
// CreateRefs a newer root's interior doodad relit, a stock root's left. Part of NativeStockTest.cpp, through
// NativeLodBases.inl: inside its anonymous namespace.

    std::array<int, 3> Rounded(const wxl_modern_wmo::bind::doodadlight::Rgb& c)
    {
        auto q = [](float v) { return static_cast<int>(std::lround(std::clamp(v, 0.0f, 1.0f) * 255.0f)); };
        return {q(c.r), q(c.g), q(c.b)};
    }

    /// The offset of a root chunk's data in a file.
    size_t ChunkData(const Bytes& file, const char (&tag)[5])
    {
        for (size_t at = 0; at + 8 <= file.size();) {
            uint32_t head[2];
            std::memcpy(head, &file[at], 8);
            if (head[0] == Tag(tag))
                return at + 8;
            at += 8 + head[1];
        }
        return 0;
    }

    void DoodadLight()
    {
        namespace dl = wxl_modern_wmo::bind::doodadlight;
        auto rgb = [](int r, int g, int b) { return dl::Rgb{r / 255.0f, g / 255.0f, b / 255.0f}; };
        const dl::Rgb ambient = rgb(14, 27, 42);
        auto run = [&](uint8_t flags, dl::Rgb color, float mddi = 1.0f, uint8_t alpha = 255, bool light = false, dl::Rgb lc = {}) {
            dl::Input in;
            in.color = color, in.flags = flags, in.mddi = mddi, in.alpha = alpha, in.ambient = ambient, in.light = light, in.lightColor = lc;
            return dl::Compute(in);
        };
        using A = std::array<int, 3>;
        Check(!dl::Differs(0x0) && !dl::Differs(0x1) && dl::Differs(0x10) && dl::Differs(0x2),
              "flags 0 (and the projected-texture bit alone): left as the client lights it (fix 112, cap 96 on MODD's colour)");
        const dl::Result black = run(0x10, rgb(0, 0, 0), 0.0f);
        Check(black.direct && Rounded(black.directColor) == A{37, 72, 112} && Rounded(black.ambientColor) == A{14, 27, 42},
              "0x10, black with MDDI 0: the WMO's ambient, raised to 112 (37,72,112) / (14,27,42) (the client: black)");
        const dl::Result low = run(0x10, rgb(128, 161, 223), 0.875f);
        Check(Rounded(low.directColor) == A{137, 181, 255} && Rounded(low.ambientColor) == A{51, 68, 96},
              "0x10, MDDI 0.875: max(MDDI, 1), the ambient added and normalised: (137,181,255) / (51,68,96)");
        const dl::Result two = run(0x2, rgb(100, 50, 25));
        Check(Rounded(two.directColor) == A{100, 50, 25} && Rounded(two.ambientColor) == A{14, 27, 42} &&
                  two.from == dl::From::kGroupCentre,
              "0x2: MODD's colour neither raised nor capped, the WMO's ambient, lit from the group's centre");
        const dl::Result twelve = run(0x12, rgb(0, 0, 0), 0.0f);
        Check(Rounded(twelve.directColor) == A{14, 27, 42} && Rounded(twelve.ambientColor) == A{14, 27, 42},
              "0x12, black with MDDI 0: the ambient as it is (14,27,42) both");
        const dl::Result molt = run(0xC, rgb(40, 59, 99), 1.0f, 6, true, dl::Rgb{27 / 255.0f * 0.5f, 80 / 255.0f * 0.5f, 104 / 255.0f * 0.5f});
        Check(Rounded(molt.directColor) == A{45, 67, 112} && Rounded(molt.ambientColor) == A{40, 59, 99} &&
                  molt.from == dl::From::kLight && !molt.lightColour,
              "0xC, alpha a MOLT index (its colour x intensity under 1): MODD's colour raised (45,67,112), MODD's ambient uncapped, "
              "lit from the light");
        const dl::Result bright = run(0x4, rgb(40, 59, 99), 1.0f, 3, true, dl::Rgb{2.0f, 128 / 255.0f * 2.0f, 0.0f});
        Check(bright.lightColour && Rounded(bright.directColor) == A{255, 128, 0} && Rounded(bright.ambientColor) == A{96, 48, 0},
              "0x4, the light's colour x intensity past 1: normalised in place of MODD's (255,128,0) / (96,48,0)");
        const dl::Result forty = run(0x40, rgb(40, 59, 99));
        Check(Rounded(forty.directColor) == A{0, 0, 0} && Rounded(forty.ambientColor) == A{0, 0, 0}, "0x40: no direct light");
        const dl::Result eighty = run(0x90, rgb(200, 100, 50), 2.0f);
        Check(Rounded(eighty.directColor) == A{37, 72, 112} && Rounded(eighty.ambientColor) == A{14, 27, 42},
              "0x90: MDDI's colour left out (0x80), the WMO's ambient");
        const dl::Result eight = run(0x8, rgb(40, 59, 99));
        Check(Rounded(eight.directColor) == A{45, 67, 112} && Rounded(eight.ambientColor) == A{40, 59, 99},
              "0x8: MODD's colour as the ambient, uncapped");

        // Through the native CreateRefs: a newer root's interior doodad (0x10, black, MDDI 0) relit by MAVG's
        // ambient of set 0 (0x11223344: (34,51,68)); a stock root's doodad left as the client made it.
        Bytes rootFile = MakeNewerRoot(1);
        const size_t modd = ChunkData(rootFile, "MODD"), mddi = ChunkData(rootFile, "MDDI");
        rootFile[modd + 3] = 0x10;
        std::memset(&rootFile[modd + 0x24], 0, 3);
        const float zero = 0.0f;
        std::memcpy(&rootFile[mddi], &zero, 4);
        static CMapObj root;
        std::memset(&root, 0, sizeof root);
        root.m_pWmoData = rootFile.data();
        root.m_wmoFileSize = static_cast<int32_t>(rootFile.size());
        std::strcpy(root.m_wmoName, "world\\wmo\\x\\lit.wmo");
        InitList(root);
        native::CMapObj_Load(&root, nullptr);
        root.m_isGroupLoaded = 1;
        static uint16_t refs[1] = {0};
        static CMapObjGroup group;
        std::memset(&group, 0, sizeof group);
        group.m_doodadRefList = refs, group.m_doodadRefListCount = 1;
        static CMapObjDef def;
        static CMapObjDefGroup defGroup;
        std::memset(&def, 0, sizeof def), std::memset(&defGroup, 0, sizeof defGroup);
        defGroup.m_flags = static_cast<MapObjFlag>(0x2);
        Empty(defGroup.m_doodadDefLinkList, offsetof(CMapBaseObjLink, m_refLink));
        std::memset(g_doodads, 0, sizeof g_doodads);
        g_placed.clear();
        native::CMapObj_CreateRefs(&root, &group, &def, &defGroup);
        const CMapDoodadDef& lit = g_doodads[0];
        Check(g_placed.size() == 1 && g_placed[0].color.r == 0 && g_placed[0].color.b == 0 && (lit.m_flags & 0x2) &&
                  lit.m_m2DiffuseColor.r == 56 && lit.m_m2DiffuseColor.g == 84 && lit.m_m2DiffuseColor.b == 112 &&
                  lit.m_m2AmbientColor.r == 34 && lit.m_m2AmbientColor.g == 51 && lit.m_m2AmbientColor.b == 68,
              "CreateRefs: MODD's colour given to the client as it is (no MDDI scaling), the doodad relit (56,84,112) / (34,51,68)");
        bind::ReleaseRoot(&root);

        static CMapObj stockRoot;
        std::memset(&stockRoot, 0, sizeof stockRoot);
        static SMODoodadDef records[1];
        static SMODoodadSet set;
        static char names[] = "a.m2";
        std::memset(records, 0, sizeof records), std::memset(&set, 0, sizeof set);
        records[0].m_flags = 0x10u << 24;
        stockRoot.m_isGroupLoaded = 1, stockRoot.m_doodadDefList = records, stockRoot.m_doodadDefCount = 1;
        stockRoot.m_doodadNameList = names, set.m_count = 1, stockRoot.m_doodadSetList = &set, stockRoot.m_doodadSetCount = 1;
        std::memset(g_doodads, 0, sizeof g_doodads);
        for (CMapDoodadDef& d : g_doodads)
            d.m_m2DiffuseColor = {1, 2, 3, 4}, d.m_m2AmbientColor = {5, 6, 7, 8};
        g_placed.clear();
        Empty(defGroup.m_doodadDefLinkList, offsetof(CMapBaseObjLink, m_refLink));
        native::CMapObj_CreateRefs(&stockRoot, &group, &def, &defGroup);
        Check(g_placed.size() == 1 && g_doodads[0].m_m2DiffuseColor.b == 1 && g_doodads[0].m_m2AmbientColor.b == 5,
              "a stock root's doodad (its MODD flags whatever they are): left as the client lights it");
    }

    /// The native SelectLights beside Wow.exe's: an interior doodad without a direction of its own lit byte for byte
    /// as Wow.exe lights it; one with a direction (from its group's centre here) lit along it, the rest the same.
    void SelectLights()
    {
        namespace dl = wxl_modern_wmo::bind::doodadlight;
        using Select = void(__fastcall*)(CMapDoodadDef*, void*, CM2Lighting*);
        const auto wow = reinterpret_cast<Select>(off::CMapDoodadDef::SelectLights);
        static SMOHeader header;
        static CMapObj root;
        static CMapObjDef def;
        static CMapObjDefGroup defGroup;
        static CMapDoodadDef plain, lit;
        std::memset(&header, 0, sizeof header), std::memset(&root, 0, sizeof root);
        std::memset(&def, 0, sizeof def), std::memset(&defGroup, 0, sizeof defGroup);
        header.m_ambColor = 0xFF2A1B0E;
        root.m_header = &header;
        def.m_mat.a0 = def.m_mat.b1 = def.m_mat.c2 = def.m_mat.d3 = 1.0f;
        defGroup.m_bbox.b = {0, 0, 0}, defGroup.m_bbox.t = {10, 10, 10};
        SMODoodadDef record{};
        record.m_flags = 0x02u << 24, record.m_position = {5, 5, 0}, record.m_color = {25, 50, 100, 255};
        for (CMapDoodadDef* d : {&plain, &lit}) {
            std::memset(d, 0, sizeof *d);
            d->m_flags = static_cast<MapObjFlag>(0x2);
        }
        bind::RootSide side;
        dl::Apply(side, &root, &def, &defGroup, 0, record, &lit);
        plain.m_m2DiffuseColor = lit.m_m2DiffuseColor, plain.m_m2AmbientColor = lit.m_m2AmbientColor;
        const C3Vector* own = dl::Direction(&lit);
        Check(own && own->x == 0.0f && own->y == 0.0f && own->z == -1.0f && !dl::Direction(&plain),
              "0x2: a direction of its own, from its group's centre to the doodad (0,0,-1); none for a doodad left");

        static CM2Lighting a, b, c, d;
        for (CM2Lighting* l : {&a, &b, &c, &d})
            std::memset(l, 0, sizeof *l);
        wow(&plain, nullptr, &a);
        native::CMapDoodadDef_SelectLights(&plain, nullptr, &b);
        Check(std::memcmp(&a, &b, sizeof a) == 0, "SelectLights: an interior doodad without a direction lit as Wow.exe lights it, byte for byte");
        wow(&lit, nullptr, &c);
        native::CMapDoodadDef_SelectLights(&lit, nullptr, &d);
        Check(d.m_sunDir.x == 0.0f && d.m_sunDir.y == 0.0f && d.m_sunDir.z == -1.0f && c.m_sunDir.z < -0.8f &&
                  std::memcmp(&c.m_sunAmbient, &d.m_sunAmbient, sizeof(C3Vector) * 3) == 0 &&
                  std::memcmp(&c.m_fogStart, &d.m_fogStart, sizeof(CM2Lighting) - offsetof(CM2Lighting, m_fogStart)) == 0 &&
                  c.m_flags == d.m_flags,
              "SelectLights: an interior doodad with a direction lit along it, its colours, fog and flags as Wow.exe's");
        dl::Forget(&lit);
        Check(!dl::Direction(&lit), "a freed doodad's direction forgotten");
        dl::Clear();
    }
