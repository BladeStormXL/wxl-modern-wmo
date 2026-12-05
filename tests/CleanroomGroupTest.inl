// SPDX-License-Identifier: GPL-3.0-or-later
// The native test's CMapObjGroup::Create, CreateDataPointers and CreateOptionalDataPointers beside Wow.exe's own, called
// by address on copies of the same client-layout files under the same stubs: group liquids against the root's bit 0x4
// and the group's bit 0x80000, a root without skybox, the antiportal, mixed and composite batches, triangle strips with
// the client's switch off and on, a liquid type set on entry, empty and uneven chunks. Then what ours means to do past
// the client (a newer root's group, a cursor past MOGP, MPY2 beside MOPY), checked against the expected result alone.
// Part of NativeStockTest.cpp: inside its anonymous namespace, after its helpers.

    namespace cleangroup
    {
        /// Where a client-layout group file's sub-chunks begin: MVER (12 bytes), MOGP's chunk head (8), its header.
        constexpr size_t kSubs = 20 + 0x44;
        constexpr size_t kHeader = 20;

        struct Sub
        {
            uint32_t tag;
            Bytes data;
        };

        /// A group file's MOGP sub-chunks in file order.
        std::vector<Sub> Split(const Bytes& group)
        {
            std::vector<Sub> out;
            uint32_t mogp;
            std::memcpy(&mogp, &group[16], 4);
            const size_t end = std::min(group.size(), size_t{20} + mogp);
            for (size_t at = kSubs; at + 8 <= end;)
            {
                uint32_t head[2];
                std::memcpy(head, &group[at], 8);
                const size_t n = std::min<size_t>(head[1], end - at - 8);
                out.push_back({head[0], Bytes(group.begin() + at + 8, group.begin() + at + 8 + n)});
                at += 8 + n;
            }
            return out;
        }

        /// The file's MVER and MOGP header with `subs` after them, MOGP's size set, `addFlags` added to the header's.
        Bytes Join(const Bytes& group, const std::vector<Sub>& subs, uint32_t addFlags = 0)
        {
            Bytes f(group.begin(), group.begin() + kSubs);
            for (const Sub& s : subs)
            {
                const uint32_t head[2] = {s.tag, static_cast<uint32_t>(s.data.size())};
                f.insert(f.end(), reinterpret_cast<const uint8_t*>(head), reinterpret_cast<const uint8_t*>(head) + 8);
                f.insert(f.end(), s.data.begin(), s.data.end());
            }
            const uint32_t mogp = static_cast<uint32_t>(f.size() - 20);
            std::memcpy(&f[16], &mogp, 4);
            uint32_t flags;
            std::memcpy(&flags, &f[kHeader + 8], 4);
            flags |= addFlags;
            std::memcpy(&f[kHeader + 8], &flags, 4);
            return f;
        }

        /// The first sub-chunk of a tag (null when there is none).
        Sub* Find(std::vector<Sub>& subs, const char (&tag)[5])
        {
            for (Sub& s : subs)
                if (s.tag == Tag(tag))
                    return &s;
            return nullptr;
        }

        /// The group file with the first chunk of a tag cut or padded to `size` bytes.
        Bytes Resized(const Bytes& group, const char (&tag)[5], size_t size)
        {
            std::vector<Sub> subs = Split(group);
            Find(subs, tag)->data.resize(size, 0x5A);
            return Join(group, subs);
        }

        /// The group file with chunks added after its last, and flags added to its header.
        Bytes Appended(const Bytes& group, std::initializer_list<Sub> more, uint32_t addFlags)
        {
            std::vector<Sub> subs = Split(group);
            subs.insert(subs.end(), more.begin(), more.end());
            return Join(group, subs, addFlags);
        }

        template <class T>
        Bytes With(Bytes group, size_t headerAt, T value)
        {
            std::memcpy(&group[kHeader + headerAt], &value, sizeof value);
            return group;
        }

        struct BatchSpec
        {
            uint32_t start;
            uint16_t count, lo, hi;
            uint8_t material;
        };

        /// The group file with its MOBA replaced by these batches, all counted as interior ones in the header.
        Bytes WithBatches(const Bytes& group, std::initializer_list<BatchSpec> batches)
        {
            std::vector<Sub> subs = Split(group);
            Bytes moba(24 * batches.size(), 0);
            size_t i = 0;
            for (const BatchSpec& b : batches)
            {
                uint8_t* p = &moba[24 * i++];
                std::memcpy(p + 0x0C, &b.start, 4), std::memcpy(p + 0x10, &b.count, 2);
                std::memcpy(p + 0x12, &b.lo, 2), std::memcpy(p + 0x14, &b.hi, 2);
                p[0x17] = b.material;
            }
            Find(subs, "MOBA")->data = moba;
            return With(Join(group, subs), 0x2A, static_cast<uint16_t>(batches.size()));
        }

        /// A group's data pointers through Wow.exe and through ours, both groups entering with `liquidType`.
        bool PointersAgreeTyped(const Bytes& file, CMapObj* parent, int32_t liquidType)
        {
            Bytes fa = file, fb = file;
            static CMapObjGroup a, b;
            std::memset(&a, 0, sizeof a);
            std::memset(&b, 0, sizeof b);
            std::memcpy(&a.m_flags, &file[kHeader + 8], 4);
            b.m_flags = a.m_flags;
            a.m_liquidType = b.m_liquidType = liquidType;
            a.m_parent = b.m_parent = parent;
            a.m_filePtr = fa.data(), b.m_filePtr = fb.data();
            a.m_fileSize = b.m_fileSize = static_cast<int32_t>(file.size());
            reinterpret_cast<Pointers>(off::CMapObjGroup::CreateDataPointers)(&a, nullptr, reinterpret_cast<SIffChunk*>(fa.data() + kSubs));
            native::CMapObjGroup_CreateDataPointers(&b, nullptr, reinterpret_cast<SIffChunk*>(fb.data() + kSubs));
            return fa == fb && SameFields(&a, &b, sizeof a, fa, fb);
        }

        uint32_t g_antiportals = 0;
        void __fastcall CountAntiportal(CMapObjGroup*, void*) { ++g_antiportals; }

        bool NoLiquidKnown(uint32_t) { return false; }

        /// A group of ours alone from its file: the data pointers from the client's cursor, the header's flags
        /// and `liquidType` on entry.
        void OursOnly(CMapObjGroup& g, Bytes& file, CMapObj* parent, int32_t liquidType = 0)
        {
            std::memset(&g, 0, sizeof g);
            std::memcpy(&g.m_flags, &file[kHeader + 8], 4);
            g.m_liquidType = liquidType;
            g.m_parent = parent;
            static char name[] = "g";
            g.m_groupName = name;
            g.m_filePtr = file.data();
            g.m_fileSize = static_cast<int32_t>(file.size());
            native::CMapObjGroup_CreateDataPointers(&g, nullptr, reinterpret_cast<SIffChunk*>(file.data() + kSubs));
        }

        /// Create beside Wow.exe's: liquids, skybox, antiportal, batches.
        void CreateCases()
        {
            Bytes keep = MakeRoot(true, false, false, 2);
            static CMapObj root;
            std::memset(&root, 0, sizeof root);
            root.m_pWmoData = keep.data();
            root.m_wmoFileSize = static_cast<int32_t>(keep.size());
            native::CMapObj_Load(&root, nullptr);
            native::CMapObj_CreateMaterials(&root, nullptr);

            // MOGP liquid values against the root's bit 0x4 (the client's own types) and the group's 0x80000; through
            // a group without MLIQ and one with it (the type then set before the optional data).
            bool same = true;
            for (uint16_t rootBit : {uint16_t{0}, uint16_t{0x4}})
            {
                root.m_header->m_flags = static_cast<uint16_t>((root.m_header->m_flags & ~0x4) | rootBit);
                for (uint32_t liquid : {0u, 1u, 2u, 3u, 4u, 15u, 21u})
                    for (uint32_t ocean : {0u, 0x80000u})
                        for (uint32_t base : {0x1u | 0x4u, 0x1000u})
                            same = same && CreatesAgree(With(MakeGroup(base | ocean, 6), 0x34, liquid), root, keep);
            }
            root.m_header->m_flags = static_cast<uint16_t>(root.m_header->m_flags & ~0x4);
            Check(same, "Create: Wow.exe's liquid type for MOGP values 0, 1-4, 15, 21, with and without the root's bit 0x4 and "
                        "the group's 0x80000, with and without MLIQ");

            // No skybox: the group's sky flag 0x40000 cleared alike.
            char* const skybox = root.m_skybox;
            bool sky = true;
            for (char* s : {skybox, static_cast<char*>(nullptr)})
            {
                root.m_skybox = s;
                sky = sky && CreatesAgree(MakeGroup(0x40000 | 0x1 | 0x4, 6), root, keep);
            }
            root.m_skybox = skybox;
            Check(sky, "Create: Wow.exe's group flags with the root's skybox and without it (m_skybox null)");

            // The antiportal: named exactly, the client's handler called once by each; another case not.
            static char names[] = "g\0antiportal\0Antiportal";
            char* const nameList = root.m_groupNameList;
            root.m_groupNameList = names;
            stock::Stub(off::CMapObjGroup::HandleAntiportal, reinterpret_cast<const void*>(&CountAntiportal));
            g_antiportals = 0;
            const bool named = CreatesAgree(With(MakeGroup(0x1 | 0x4, 6), 0x00, uint32_t{2}), root, keep) && g_antiportals == 2;
            g_antiportals = 0;
            const bool cased = CreatesAgree(With(MakeGroup(0x1 | 0x4, 6), 0x00, uint32_t{13}), root, keep) && g_antiportals == 0;
            stock::Stub(off::CMapObjGroup::HandleAntiportal, reinterpret_cast<const void*>(&StubHandleAntiportal));
            root.m_groupNameList = nameList;
            Check(named && cased, "Create: a group named \"antiportal\" handed to the client's handler by both; \"Antiportal\" by neither");

            // Batches: material 0 opaque, 1 opaque composite (shader 6), 2 blended; in every order, an empty batch at
            // index 0 (its last index wraps), no batch at all.
            SMOMaterial* m = root.m_materialList;
            const SMOMaterial saved[3] = {m[0], m[1], m[2]};
            m[0].m_blendMode = 0, m[0].m_shader = 0;
            m[1].m_blendMode = 0, m[1].m_shader = 6;
            m[2].m_blendMode = 1, m[2].m_shader = 0;
            const Bytes group = MakeGroup(0x1 | 0x4, 6);
            const bool batches =
                CreatesAgree(WithBatches(group, {{0, 6, 0, 3, 0}, {6, 6, 2, 5, 0}}), root, keep) &&
                CreatesAgree(WithBatches(group, {{6, 6, 2, 5, 0}, {0, 6, 1, 4, 1}}), root, keep) &&
                CreatesAgree(WithBatches(group, {{0, 6, 0, 3, 0}, {6, 6, 2, 5, 2}}), root, keep) &&
                CreatesAgree(WithBatches(group, {{6, 6, 2, 5, 2}, {0, 6, 0, 3, 1}}), root, keep) &&
                CreatesAgree(WithBatches(group, {{3, 3, 1, 2, 0}, {0, 6, 0, 3, 1}, {6, 6, 2, 5, 2}, {9, 3, 4, 5, 0}}), root, keep) &&
                CreatesAgree(WithBatches(group, {{0, 0, 0, 0, 0}, {6, 6, 2, 5, 0}}), root, keep) &&
                CreatesAgree(WithBatches(group, {{0, 0, 7, 1, 1}}), root, keep) &&
                CreatesAgree(Resized(group, "MOBA", 0), root, keep) &&
                CreatesAgree(Resized(group, "MOVT", 12 * 6 + 5), root, keep);
            m[0] = saved[0], m[1] = saved[1], m[2] = saved[2];
            Check(batches, "Create: Wow.exe's index and vertex range, opaque and two-layer bits for mixed and composite batches, "
                           "an empty batch, no batch, uneven vertices");
        }

        /// The data pointers beside Wow.exe's: strips, a liquid type on entry, empty and uneven chunks.
        void PointerCases()
        {
            static CMapObj parent;
            static SMOHeader header;
            std::memset(&parent, 0, sizeof parent);
            std::memset(&header, 0, sizeof header);
            parent.m_header = &header;

            // MORI and MORB after the flagged chunks, with the client's strip switch off then on.
            Bytes morb(16, 0);
            const uint32_t starts[2] = {5, 0x10000};
            const uint16_t counts[2] = {7, 3};
            for (int i = 0; i < 2; ++i)
                std::memcpy(&morb[8 * i], &starts[i], 4), std::memcpy(&morb[8 * i + 4], &counts[i], 2);
            const Sub strips[2] = {{Tag("MORI"), Fill(2 * 9, 12)}, {Tag("MORB"), morb}};
            auto& enabled = *reinterpret_cast<uint8_t*>(off::CMap::s_enableTriangleStrips);
            const uint8_t was = enabled;
            bool same = true;
            for (uint8_t on : {uint8_t{0}, uint8_t{1}})
            {
                enabled = on;
                for (uint32_t rootFlags : {0u, 8u})
                    for (uint32_t flags : {0x0u, 0x1u | 0x4u, 0x1u | 0x4u | 0x1000u})
                    {
                        header.m_flags = static_cast<uint16_t>(rootFlags);
                        same = same && PointersAgree(Appended(MakeGroup(flags, 6), {strips[0], strips[1]}, 0x20000), &parent);
                    }
            }
            enabled = was;
            Check(same, "CreateOptionalDataPointers: Wow.exe's strips (MORI, MORB) with s_enableTriangleStrips 0 and 1");

            // A liquid type set on entry: not typed again.
            same = true;
            for (int32_t type : {0, 3, 14, 100})
                same = same && PointersAgreeTyped(MakeGroup(0x1000, 6), &parent, type) &&
                       PointersAgreeTyped(MakeGroup(0x1 | 0x4 | 0x1000, 6), &parent, type);
            Check(same, "CreateOptionalDataPointers: Wow.exe's liquid with m_liquidType set on entry");

            // MOTV and MOBA of size 0; MOVT not a multiple of 12.
            same = true;
            for (uint32_t rootFlags : {0u, 8u})
            {
                header.m_flags = static_cast<uint16_t>(rootFlags);
                for (uint32_t flags : {0x0u, 0x4u, 0x2000000u | 0x1000000u | 0x4u})
                {
                    const Bytes g = MakeGroup(flags, 6);
                    same = same && PointersAgree(Resized(g, "MOTV", 0), &parent) && PointersAgree(Resized(g, "MOBA", 0), &parent) &&
                           PointersAgree(Resized(g, "MOVT", 12 * 6 + 5), &parent) && PointersAgree(Resized(g, "MOVT", 12 * 6 - 1), &parent);
                }
            }
            header.m_flags = 0;
            Check(same, "CreateDataPointers: Wow.exe's fields for MOTV and MOBA of size 0 and MOVT not a multiple of 12");
        }

        /// Ours alone: a newer root's group (flags without chunks, liquids, doodads by FileDataID), a client root's group
        /// lacking a flagged chunk, a cursor past MOGP, MPY2 beside MOPY.
        void OursAloneCases()
        {
            bind::SetNameSource(&FakeNames);
            Bytes rootFile = MakeNewerRoot(1);
            static CMapObj root;
            std::memset(&root, 0, sizeof root);
            root.m_pWmoData = rootFile.data();
            root.m_wmoFileSize = static_cast<int32_t>(rootFile.size());
            std::strcpy(root.m_wmoName, "world\\wmo\\x\\cleanroom.wmo");
            InitList(root);
            native::CMapObj_Load(&root, nullptr);
            bind::RootSide* side = bind::SideOf(&root);
            Check(side && root.m_materialsCount == 3, "a newer root for the group checks: its side made, three materials");
            if (!side)
                return;
            static CMapObjGroup g;

            // MLIQ too short for its head, or for its tiles: the flag cleared and counted, no type.
            bool shortLiquid = true;
            for (size_t size : {size_t{20}, size_t{30 + 32}})
            {
                Bytes f = Resized(MakeGroup(0x1000, 6), "MLIQ", size);
                const bind::Counts before = bind::GetCounts();
                OursOnly(g, f, &root, 9);
                shortLiquid = shortLiquid && !(g.m_flags & 0x1000) && g.m_liquidType == 0 && !g.m_liquidVertexList &&
                              bind::GetCounts().flagsCleared == before.flagsCleared + 1;
            }
            Check(shortLiquid, "a newer root's MLIQ too short for its head or its tiles: flag 0x1000 cleared and counted, no type");

            // MLIQ naming material 5 of 3: left out (not counted as a cleared flag), its fields as written.
            Bytes f = MakeGroup(0x1000, 6);
            bind::Counts before = bind::GetCounts();
            OursOnly(g, f, &root, 9);
            const bind::Counts& after = bind::GetCounts();
            Check(!(g.m_flags & 0x1000) && g.m_liquidType == 0 && g.m_liquidMaterialId == 5 && g.m_liquidVerts.x == 2 &&
                      g.m_liquidTiles.y == 1 && after.liquidsNoMaterial == before.liquidsNoMaterial + 1 &&
                      after.flagsCleared == before.flagsCleared,
                  "a newer root's liquid naming a material past the root's: left out, counted, its fields kept");

            // Material 1: kept when its type is known (no new typing), left out when it is not.
            std::vector<Sub> subs = Split(f);
            Find(subs, "MLIQ")->data[28] = 1;
            f = Join(f, subs);
            bind::SetLiquidCheck(&AllLiquidsKnown);
            before = bind::GetCounts();
            OursOnly(g, f, &root, 7);
            const auto* vertices = reinterpret_cast<const uint8_t*>(g.m_liquidVertexList);
            const bool kept = (g.m_flags & 0x1000) && g.m_liquidType == 7 && bind::GetCounts().liquidsKept == before.liquidsKept + 1 &&
                              reinterpret_cast<const uint8_t*>(g.m_liquidTileList) == vertices + 8 * 2 * 2;
            bind::SetLiquidCheck(&NoLiquidKnown);
            before = bind::GetCounts();
            OursOnly(g, f, &root, 7);
            const bool refused = !(g.m_flags & 0x1000) && g.m_liquidType == 0 && bind::GetCounts().liquidsLeftOut == before.liquidsLeftOut + 1;
            bind::SetLiquidCheck(nullptr);
            Check(kept && refused, "a newer root's liquid of a type set on entry: kept when the tables know it, left out when not");

            // Extra colours: one MOCV is the vertex colours when 0x4 is set (0x1000000 cleared), the extra ones when not.
            Bytes one = MakeGroup(0x1000000, 6);
            OursOnly(g, one, &root);
            const bool asExtra = (g.m_flags & 0x1000000) && !g.m_colorVertexList && g.m_colorVertexListExtraSize == 6;
            Bytes both = With(one, 0x08, uint32_t{0x1000000 | 0x4});
            OursOnly(g, both, &root);
            const bool asColors = !(g.m_flags & 0x1000000) && (g.m_flags & 0x4) && g.m_colorVertexListSize == 6 && !g.m_colorVertexListExtra;
            Check(asExtra && asColors, "one MOCV: the extra colours without 0x4; with 0x4 the vertex colours, 0x1000000 cleared");

            // Doodads named by FileDataID with the setting Doodads off: left out, counted, the flag kept.
            Bytes doodads = MakeGroup(0x800, 6);
            bind::g_features.doodads = false;
            before = bind::GetCounts();
            OursOnly(g, doodads, &root);
            bind::g_features.doodads = true;
            Check((g.m_flags & 0x800) && !g.m_doodadRefList && bind::GetCounts().doodadsLeftOut == before.doodadsLeftOut + 1,
                  "a newer root's doodads by FileDataID with Doodads off: left out, counted, flag 0x800 kept");
            bind::ReleaseRoot(&root);

            // A client root's group lacking its flagged MOLR: nothing written, the flag kept.
            static CMapObj plain;
            static SMOHeader header;
            std::memset(&plain, 0, sizeof plain);
            std::memset(&header, 0, sizeof header);
            plain.m_header = &header;
            Bytes lights = Join(MakeGroup(0x0, 6), Split(MakeGroup(0x0, 6)), 0x200);
            OursOnly(g, lights, &plain);
            Check((g.m_flags & 0x200) && !g.m_lightRefList && g.m_lightRefListCount == 0,
                  "a client root's group without its flagged MOLR: the flag kept, nothing written");

            // A cursor past MOGP: every required slot empty, its count 0.
            Bytes plainFile = MakeGroup(0x0, 6);
            std::memset(&g, 0, sizeof g);
            g.m_parent = &plain;
            g.m_filePtr = plainFile.data();
            g.m_fileSize = static_cast<int32_t>(plainFile.size());
            const uintptr_t past = reinterpret_cast<uintptr_t>(plainFile.data()) + plainFile.size() + 8;
            native::CMapObjGroup_CreateDataPointers(&g, nullptr, reinterpret_cast<SIffChunk*>(past));
            const void* empty = bind::EmptySlot();
            Check(g.m_polyList == empty && g.m_indices == empty && g.m_vertexList == empty && g.m_normalList == empty &&
                      g.m_textureVertexList == empty && g.m_batchList == empty && !g.m_polyListSize && !g.m_indicesCount &&
                      !g.m_vertexListCount && !g.m_normalListCount && !g.m_textureVertexListCount && !g.m_batchListCount,
                  "CreateDataPointers with a cursor past MOGP: every required slot empty, every count 0");

            // MPY2 beside MOPY: MOPY's 2-byte faces; MPY2 alone with WidePolys off: no faces.
            Bytes withWide = Appended(MakeGroup(0x0, 6), {{Tag("MPY2"), Fill(4 * 5, 3)}}, 0);
            OursOnly(g, withWide, &plain);
            const bool mopyWins = g.m_polyListSize == 4 && reinterpret_cast<uint8_t*>(g.m_polyList) == withWide.data() + kSubs + 8;
            Bytes wideOnly = Swap(MakeGroup(0x0, 6), "MOPY", "MZZZ");
            wideOnly = Appended(wideOnly, {{Tag("MPY2"), Fill(4 * 5, 3)}}, 0);
            bind::g_features.widePolys = false;
            OursOnly(g, wideOnly, &plain);
            bind::g_features.widePolys = true;
            const bool noFaces = g.m_polyListSize == 0 && g.m_polyList == empty;
            OursOnly(g, wideOnly, &plain);
            const bool wideFaces = g.m_polyListSize == 5;
            Check(mopyWins && noFaces && wideFaces,
                  "faces: MOPY beside MPY2 wins; MPY2 alone read at 4 bytes, none with WidePolys off");
        }
    }

    void CleanroomGroupCreate()
    {
        cleangroup::PointerCases();
        cleangroup::CreateCases();
        cleangroup::OursAloneCases();
    }
