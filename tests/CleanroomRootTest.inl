// SPDX-License-Identifier: GPL-3.0-or-later
// The native test's root load and material creation beside Wow.exe's own: CMapObj::Load and CreateMaterials on
// made-up roots the client reads alike (odd chunk sizes, NaN and infinite portal planes, group flags without a
// skybox, an empty MCVP), then CMapObj::CreateMaterial called by address on the same materials (every client shader,
// present and empty names, shaders on and off, materials made already, an index slot with high bits). Then the cases
// where ours means to differ (chunks by tag, newer roots), checked against the expected result alone.
// Part of NativeStockTest.cpp: inside its anonymous namespace, after RootsAgree and CreatesAgree.

    /// A made-up file's top-level chunks, to edit a root chunk by chunk.
    struct RootPart
    {
        uint32_t tag;
        Bytes data;
    };
    using RootParts = std::vector<RootPart>;

    RootParts SplitRoot(const Bytes& file)
    {
        RootParts parts;
        for (size_t at = 0; at + 8 <= file.size();)
        {
            uint32_t head[2];
            std::memcpy(head, &file[at], 8);
            const size_t end = std::min(file.size(), at + 8 + head[1]);
            parts.push_back({head[0], Bytes(file.begin() + static_cast<ptrdiff_t>(at + 8), file.begin() + static_cast<ptrdiff_t>(end))});
            at = end;
        }
        return parts;
    }

    Bytes JoinRoot(const RootParts& parts)
    {
        Bytes file;
        for (const RootPart& part : parts)
        {
            const uint32_t head[2] = {part.tag, static_cast<uint32_t>(part.data.size())};
            file.insert(file.end(), reinterpret_cast<const uint8_t*>(head), reinterpret_cast<const uint8_t*>(head) + 8);
            file.insert(file.end(), part.data.begin(), part.data.end());
        }
        return file;
    }

    /// The data of a tag's first chunk (the made-up roots have each tag once).
    Bytes& Data(RootParts& parts, const char (&tag)[5])
    {
        for (RootPart& part : parts)
            if (part.tag == Tag(tag))
                return part.data;
        std::printf("  no %s in the made-up root\n", tag);
        std::abort();
    }

    /// A chunk's data in a file, the last of its tag (as the native load takes it), or null; its size in `size`.
    const uint8_t* ChunkIn(const Bytes& file, uint32_t tag, uint32_t& size)
    {
        const uint8_t* found = nullptr;
        size = 0;
        for (size_t at = 0; at + 8 <= file.size();)
        {
            uint32_t head[2];
            std::memcpy(head, &file[at], 8);
            if (at + 8 + head[1] > file.size())
                break;
            if (head[0] == tag)
                found = &file[at + 8], size = head[1];
            at += 8 + head[1];
        }
        return found;
    }

    const uint8_t* ChunkIn(const Bytes& file, const char (&tag)[5], uint32_t& size) { return ChunkIn(file, Tag(tag), size); }

    /// A client root's tables as the native load must point them for its file, found by tag: each table at its
    /// chunk's data (the empty slot when absent), each count the size over its record; MOHD only when whole; MCVP
    /// only when present; the skybox at MOSB's name when it gives one.
    bool LoadedByTag(const CMapObj& r, const Bytes& file)
    {
        bool ok = true;
        const auto table = [&](const void* data, int64_t count, const char (&tag)[5], uint32_t record) {
            uint32_t size;
            const uint8_t* at = ChunkIn(file, tag, size);
            const bool good = at ? data == at && count == size / record : data == bind::EmptySlot() && count == 0;
            if (!good)
                ok = false, std::printf("  %s is not where its tag is\n", tag);
        };
        uint32_t size;
        const uint8_t* mohd = ChunkIn(file, "MOHD", size);
        if (r.m_header != reinterpret_cast<const void*>(mohd && size >= sizeof(SMOHeader) ? mohd : bind::EmptySlot()))
            ok = false, std::printf("  MOHD is not where its tag is\n");
        table(r.m_textureNameList, r.m_texturesSize, "MOTX", 1);
        table(r.m_materialList, r.m_materialsCount, "MOMT", 64);
        table(r.m_groupNameList, r.m_groupNameSize, "MOGN", 1);
        table(r.m_groupInfo, r.m_groupInfoCount, "MOGI", 32);
        table(r.m_portalVertexList, r.m_planeVertCount, "MOPV", 12);
        table(r.m_portalList, r.m_portalsCount, "MOPT", 20);
        table(r.m_portalRefList, r.m_portalRefCount, "MOPR", 8);
        table(r.m_visBlockVertList, r.m_visBlockVertCount, "MOVV", 12);
        table(r.m_visBlockList, r.m_visBlockCount, "MOVB", 4);
        table(r.m_lightList, r.m_ligtsCount, "MOLT", 48);
        table(r.m_doodadSetList, r.m_doodadSetCount, "MODS", 32);
        table(r.m_doodadNameList, r.m_doodadNameSize, "MODN", 1);
        table(r.m_doodadDefList, r.m_doodadDefCount, "MODD", 40);
        table(r.m_fogList, r.m_fogsCount, "MFOG", 48);
        const uint8_t* mcvp = ChunkIn(file, "MCVP", size);
        if (mcvp ? r.m_convexVolumePlanes != reinterpret_cast<const void*>(mcvp) || r.m_convexVolumePlaneCount != static_cast<int32_t>(size / 16)
                 : r.m_convexVolumePlanes || r.m_convexVolumePlaneCount)
            ok = false, std::printf("  MCVP is not where its tag is\n");
        const uint8_t* mosb = ChunkIn(file, "MOSB", size);
        if (r.m_skybox != reinterpret_cast<const char*>(mosb && size && *mosb ? mosb : nullptr))
            ok = false, std::printf("  the skybox is not MOSB's name\n");
        return ok;
    }

    /// Two roots equal past their tables and their file (the fields the load does not write).
    bool SameRest(const CMapObj& a, const CMapObj& b)
    {
        static CMapObj ca, cb;
        std::memcpy(&ca, &a, sizeof ca);
        std::memcpy(&cb, &b, sizeof cb);
        for (CMapObj* r : {&ca, &cb})
        {
            auto* bytes = reinterpret_cast<uint8_t*>(r);
            const auto from = reinterpret_cast<uint8_t*>(&r->m_header), to = reinterpret_cast<uint8_t*>(&r->m_materialsCount) + 4;
            std::memset(from, 0, static_cast<size_t>(to - from));
            std::memset(bytes + (reinterpret_cast<uint8_t*>(&r->m_pWmoData) - bytes), 0, 8);   // m_pWmoData, m_wmoFileSize
        }
        return std::memcmp(&ca, &cb, sizeof ca) == 0;
    }

    /// Every chunk of `expected` holds the same bytes in `file`, found by tag.
    bool SameChunks(const Bytes& file, const Bytes& expected)
    {
        for (size_t at = 0; at + 8 <= expected.size();)
        {
            uint32_t head[2], size;
            std::memcpy(head, &expected[at], 8);
            const uint8_t* found = ChunkIn(file, head[0], size);
            if (!found || size != head[1] || std::memcmp(found, &expected[at + 8], size) != 0)
                return false;
            at += 8 + head[1];
        }
        return true;
    }

    void LoadNative(CMapObj& root, Bytes& file)
    {
        std::memset(&root, 0, sizeof root);
        root.m_pWmoData = file.data();
        root.m_wmoFileSize = static_cast<int32_t>(file.size());
        std::strcpy(root.m_wmoName, "world\\wmo\\x\\cleanroom.wmo");
        native::CMapObj_Load(&root, nullptr);
    }

    /// The Load cases of ClientFiles past MakeRoot's own, then the cases where ours reads by tag.
    void CleanroomLoad()
    {
        static CMapObj a, b;
        Bytes fa, fb;
        const auto agree = [&](const Bytes& file, const char* what) {
            const bool same = RootsAgree(file, a, b, fa, fb);
            if (!same)
                std::printf("  Load differs: %s\n", what);
            return same;
        };
        bool same = true;
        for (const Bytes& mosb : {Bytes{'s', 'k', 'y', '.', 'm', '2', 0}, Bytes{0, 0, 0, 0, 0}, Bytes{'s', 0}})
        {
            RootParts parts = SplitRoot(MakeRoot(true, false, false, 2));
            Data(parts, "MOSB") = mosb;
            same = agree(JoinRoot(parts), "MOSB of a size past a multiple of 4") && same;
        }
        Check(same, "CMapObj::Load: Wow.exe's fields and bytes for a MOSB of a size past a multiple of 4");

        // Planes (n, d) as bits: n NaN with d finite, d +inf and -inf, a signalling NaN, a negative NaN with a payload,
        // every component NaN.
        const uint32_t qnan = 0x7FC00000, one = 0x3F800000;
        const uint32_t planes[][4] = {{qnan, 0, one, one},       {0, 0, one, 0x7F800000}, {0, 0, one, 0xFF800000},
                                      {0, one, 0, 0x7F800001},   {one, 0, 0, 0xFFC12345}, {qnan, qnan, qnan, qnan}};
        {
            RootParts parts = SplitRoot(MakeRoot(false, false, false, 2));
            Bytes mopt(20 * std::size(planes), 0);
            for (size_t i = 0; i < std::size(planes); ++i)
                std::memcpy(&mopt[20 * i + 4], planes[i], 16);
            Data(parts, "MOPT") = mopt;
            same = agree(JoinRoot(parts), "portal planes");
        }
        Check(same, "CMapObj::Load: Wow.exe's portal planes for d infinite, n NaN, a signalling NaN and a negative NaN in d");

        same = true;
        const uint32_t flags[4] = {0xFFFFFFFFu, 0x00040001u, 0u, 0xFFFBFFFFu};
        for (bool sky : {false, true})
        {
            RootParts parts = SplitRoot(MakeRoot(sky, false, false, 4));
            Bytes& mogi = Data(parts, "MOGI");
            for (size_t i = 0; i < 4; ++i)
                std::memcpy(&mogi[32 * i], &flags[i], 4);
            same = agree(JoinRoot(parts), sky ? "group flags with a skybox" : "group flags without a skybox") && same;
        }
        Check(same, "CMapObj::Load: Wow.exe's group flags (0x40000 cleared without a skybox, every other bit kept)");

        same = true;
        {
            RootParts parts = SplitRoot(MakeRoot(true, false, true, 2));
            Data(parts, "MOMT").resize(65);
            same = agree(JoinRoot(parts), "MOMT of 65 bytes");
            parts = SplitRoot(MakeRoot(false, true, true, 2));
            const auto grow = [&](const char (&tag)[5], size_t extra) {
                Bytes& data = Data(parts, tag);
                const Bytes more = Fill(extra, 0x5A);
                data.insert(data.end(), more.begin(), more.end());
            };
            grow("MOGI", 5), grow("MOPV", 5), grow("MOPT", 3), grow("MOPR", 1), grow("MOVV", 1), grow("MOVB", 3);
            grow("MOLT", 1), grow("MODS", 7), grow("MODD", 9), grow("MFOG", 5), grow("MCVP", 5);
            same = agree(JoinRoot(parts), "tables past a multiple of their record") && same;
        }
        Check(same, "CMapObj::Load: Wow.exe's counts for chunks past a multiple of their record (MOMT of 65 bytes, every table)");
        {
            RootParts parts = SplitRoot(MakeRoot(true, false, false, 2));
            parts.push_back({Tag("MCVP"), {}});
            same = agree(JoinRoot(parts), "an empty MCVP after MFOG");
        }
        Check(same, "CMapObj::Load: Wow.exe's fields for an empty MCVP right after MFOG");

        // Where ours means to differ: chunks by tag in any order, unknown chunks passed over, MCVP anywhere, a short
        // MOHD left out. Each against the root ours reads from the client's own order.
        static CMapObj expected, moved;
        const Bytes original = MakeRoot(true, true, true, 2);
        Bytes fe = original;
        LoadNative(expected, fe);
        const auto byTag = [&](RootParts parts, bool sameRest) {
            Bytes fm = JoinRoot(parts);
            LoadNative(moved, fm);
            return LoadedByTag(moved, fm) && (!sameRest || (SameRest(moved, expected) && SameChunks(fm, fe)));
        };
        RootParts parts = SplitRoot(original);
        const auto at = [&](const char (&tag)[5]) {
            size_t i = 0;
            while (i < parts.size() && parts[i].tag != Tag(tag))
                ++i;
            return parts.begin() + static_cast<ptrdiff_t>(i);
        };
        std::rotate(at("MOMT"), at("MOGI"), at("MOGI") + 1);   // MOGI before MOMT
        const bool permuted = byTag(parts, true);
        parts = SplitRoot(original);
        parts.insert(at("MOHD") + 1, {Tag("MZZZ"), Fill(13, 3)});
        const bool unknown = byTag(parts, true);
        Check(permuted && unknown && LoadedByTag(expected, fe),
              "CMapObj::Load by tag: MOGI before MOMT, or an unknown chunk of 13 bytes after MOHD: the client order's fields");
        parts = SplitRoot(MakeRoot(true, false, false, 2));
        parts.push_back({Tag("MZZZ"), Fill(4, 1)});
        parts.push_back({Tag("MCVP"), Fill(16 * 3, 10)});
        const bool convex = byTag(parts, false) && moved.m_convexVolumePlaneCount == 3;
        parts = SplitRoot(MakeRoot(true, false, false, 2));
        Data(parts, "MOHD").resize(32);
        const bool shortHeader = byTag(parts, false) && moved.m_header == reinterpret_cast<SMOHeader*>(bind::EmptySlot());
        Check(convex && shortHeader, "CMapObj::Load by tag: MCVP read past an unknown chunk after MFOG; a short MOHD left for the empty slot");
    }

    using MaterialFn = void(__fastcall*)(CMapObj*, void*, uint32_t);

    struct MaterialCase
    {
        uint32_t shader, texture1, texture2;
    };

    /// MOTX of the material roots: "a.blp" at 0, "b.blp" at 6, an empty name at 12.
    constexpr uint32_t kNameA = 0, kNameB = 6, kNameEmpty = 12;

    /// A client root (MakeRoot's) whose materials are the cases (shader, texture_1, texture_2) over Fill's bytes.
    Bytes MaterialRoot(const std::vector<MaterialCase>& cases, bool newer = false)
    {
        RootParts parts = SplitRoot(MakeRoot(true, false, false, 2));
        Data(parts, "MOTX") = Bytes{'a', '.', 'b', 'l', 'p', 0, 'b', '.', 'b', 'l', 'p', 0, 0, 0, 0, 0};
        Bytes momt = Fill(64 * cases.size(), 1);
        for (size_t m = 0; m < cases.size(); ++m)
        {
            std::memcpy(&momt[64 * m + 0x04], &cases[m].shader, 4);
            std::memcpy(&momt[64 * m + 0x0C], &cases[m].texture1, 4);
            std::memcpy(&momt[64 * m + 0x18], &cases[m].texture2, 4);
        }
        Data(parts, "MOMT") = momt;
        if (newer)
            parts.push_back({Tag("MODI"), Bytes(4, 0)});   // a side, its textures still by MOTX
        return JoinRoot(parts);
    }

    std::string Joined(const std::vector<std::string>& names)
    {
        std::string out;
        for (const std::string& name : names)
            out += (out.empty() ? "'" : ", '") + name + "'";
        return out;
    }

    /// One material made by Wow.exe's CreateMaterial on `a` and by ours on `b`, the index in a stack slot: the names
    /// each loaded, the material, every other material and the roots.
    bool MaterialAgrees(MaterialFn client, CMapObj& a, CMapObj& b, const Bytes& fa, const Bytes& fb, uint32_t slot)
    {
        g_textures.clear();
        client(&a, nullptr, slot);
        const std::vector<std::string> stock = g_textures;
        g_textures.clear();
        native::CMapObj_CreateMaterial(&b, nullptr, slot);
        const uint32_t index = slot;
        const bool same = stock == g_textures && std::memcmp(&a.m_materialList[index], &b.m_materialList[index], sizeof(SMOMaterial)) == 0 &&
                          fa == fb && SameFields(&a, &b, sizeof a, fa, fb);
        static int told = 0;
        if (!same && told++ < 8)
            std::printf("  CreateMaterial(%u) differs: Wow.exe loaded [%s], ours [%s]\n", slot, Joined(stock).c_str(), Joined(g_textures).c_str());
        return same;
    }

    void CleanroomMaterial()
    {
        stock::Unstub(off::CMapObj::CreateMaterial);
        const auto client = reinterpret_cast<MaterialFn>(off::CMapObj::CreateMaterial);
        auto& shaders = *reinterpret_cast<int32_t*>(off::CShaderEffect::s_enableShaders);
        const int32_t savedShaders = shaders;
        static CMapObj a, b;
        Bytes fa, fb;

        // Every client shader and 7, 23, with the first name present or empty and the second present or empty.
        std::vector<MaterialCase> cases;
        for (uint32_t shader : {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 23u})
            for (uint32_t first : {kNameA, kNameEmpty})
                for (uint32_t second : {kNameB, kNameEmpty})
                    cases.push_back({shader, first, second});
        const Bytes file = MaterialRoot(cases);
        bool loaded = true, same = true, again = true;
        for (int32_t enabled : {1, 0})
        {
            shaders = enabled;
            loaded = RootsAgree(file, a, b, fa, fb) && loaded;
            for (uint32_t i = 0; i < cases.size(); ++i)
                same = MaterialAgrees(client, a, b, fa, fb, i) && same;
            // Made already: the first handle is set, neither loads anything.
            for (uint32_t i = 0; i < cases.size(); ++i)
                again = MaterialAgrees(client, a, b, fa, fb, i) && g_textures.empty() && again;
        }
        shaders = savedShaders;
        Check(loaded && same, "CMapObj::CreateMaterial: Wow.exe's names, handles and shaders for every material (shaders 0 to 7 "
                              "and 23, names present and empty, CShaderEffect::s_enableShaders 1 and 0)");
        Check(again, "CMapObj::CreateMaterial on a material made already: no texture loaded, as Wow.exe");

        // The index slot's high bits: materials i and 256 + i name other textures; the client reads all 32 bits of the
        // slot, so 0x100 + i makes material 256 + i, in Wow.exe as in ours.
        std::vector<MaterialCase> wide(260, MaterialCase{0, kNameA, kNameA});
        for (uint32_t i = 0; i < 4; ++i)
            wide[i] = {3, kNameA, kNameB}, wide[256 + i] = {5, kNameB, kNameA};
        const Bytes wideFile = MaterialRoot(wide);
        shaders = 1;
        bool whole = RootsAgree(wideFile, a, b, fa, fb);
        for (uint32_t i = 0; i < 4; ++i)
        {
            const uint32_t slot = 0x100 | i;
            g_textures.clear();
            client(&a, nullptr, slot);
            const std::vector<std::string> stock = g_textures;
            g_textures.clear();
            native::CMapObj_CreateMaterial(&b, nullptr, slot);
            uint32_t at[2][2];
            for (uint32_t m = 0; m < 2; ++m)
                at[m][0] = a.m_materialList[m ? 256 + i : i].m_runTimeData[2], at[m][1] = b.m_materialList[m ? 256 + i : i].m_runTimeData[2];
            std::printf("  slot 0x%X: Wow.exe loaded [%s] (material %u handle %u, material %u handle %u); ours [%s] (%u, %u)\n", slot,
                        Joined(stock).c_str(), i, at[0][0], 256 + i, at[1][0], Joined(g_textures).c_str(), at[0][1], at[1][1]);
            whole = stock == g_textures && fa == fb && at[0][0] == at[0][1] && at[1][0] == at[1][1] && whole;
        }
        shaders = savedShaders;
        Check(whole, "CMapObj::CreateMaterial: index 0x100 + i makes material 256 + i, not material i, in Wow.exe as in "
                     "ours");

        // Where ours means to differ: a newer root (names by FileDataID, stock families, our programs' textures).
        bind::SetNameSource(&FakeNames);
        for (const char* name : {"world\\a.blp", "world\\b.blp", "world\\c.blp", "world\\d.blp", "world\\e.blp"})
            g_files.insert(name);
        Bytes newerFile = MakeNewerRoot(2);
        static CMapObj newer;
        LoadNative(newer, newerFile);
        native::CMapObj_CreateMaterials(&newer, nullptr);
        bind::RootSide* side = bind::SideOf(&newer);
        const bind::Counts before = bind::GetCounts();
        std::vector<std::string> names[3];
        for (uint32_t m = 0; m < 3; ++m)
        {
            g_textures.clear();
            native::CMapObj_CreateMaterial(&newer, nullptr, m);
            names[m] = g_textures;
        }
        const bool programs = wxl_modern_wmo::draw::programs::Usable(23);
        const std::vector<std::string> second = programs ? std::vector<std::string>{"world\\b.blp", "world\\c.blp", "world\\e.blp", "world\\d.blp"}
                                                         : std::vector<std::string>{"world\\b.blp"};
        const bind::Counts& after = bind::GetCounts();
        bool slots = side != nullptr;
        for (uint32_t k = 0; side && k < 9; ++k)
            slots = slots && (side->materials[1].textures[k] != nullptr) == (programs && (k == 1 || k == 2 || k == 7)) &&
                    !side->materials[2].textures[k];
        Check(side && names[0] == std::vector<std::string>{"world\\a.blp"} && names[1] == second &&
                  names[2] == std::vector<std::string>{"createcrappygreentexture.blp"} && slots,
              "CreateMaterial on a newer root: names by FileDataID, the placeholder for one nothing names, our programs' "
              "textures only where they draw the file's shader");
        Check(side && newer.m_materialList[1].m_shader == 0 && newer.m_materialList[2].m_shader == 4 && side->materials[1].shader == 23 &&
                  side->materials[2].shader == 7 && after.shadersMapped == before.shadersMapped + 2,
              "shaders 23 and 7 of a newer root drawn by their stock family (7 then made opaque), the file's ids kept, counted");
        const Bytes snapshot = newerFile;
        g_textures.clear();
        native::CMapObj_CreateMaterial(&newer, nullptr, 3);
        native::CMapObj_CreateMaterial(&newer, nullptr, 0x10000);
        Check(g_textures.empty() && newerFile == snapshot, "CreateMaterial past a newer root's materials: nothing loaded or written");
        bind::ReleaseRoot(&newer);

        // A root with a side whose textures are still named by MOTX: no stock family, the second texture as the client.
        Bytes byNameFile = MaterialRoot({{23, kNameA, kNameEmpty}, {7, kNameB, kNameEmpty}}, true);
        static CMapObj byName;
        LoadNative(byName, byNameFile);
        native::CMapObj_CreateMaterials(&byName, nullptr);
        const uint32_t mapped = bind::GetCounts().shadersMapped;
        g_textures.clear();
        native::CMapObj_CreateMaterial(&byName, nullptr, 0);
        native::CMapObj_CreateMaterial(&byName, nullptr, 1);
        native::CMapObj_CreateMaterial(&byName, nullptr, 2);
        Check(bind::SideOf(&byName) && !bind::SideOf(&byName)->textureIds &&
                  g_textures == std::vector<std::string>{"a.blp", "", "b.blp", ""} && byName.m_materialList[0].m_shader == 23 &&
                  byName.m_materialList[1].m_shader == 7 && bind::GetCounts().shadersMapped == mapped,
              "CreateMaterial on a side root named by MOTX: names by MOTX, shaders kept, the second texture loaded even empty");
        bind::ReleaseRoot(&byName);
    }
