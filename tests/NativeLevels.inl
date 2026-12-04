// SPDX-License-Identifier: GPL-3.0-or-later
// The native test's LOD levels: read from MOHD and GFID, their level groups' lifetime.
// Part of NativeStockTest.cpp: inside its anonymous namespace, after its helpers.

    /// A newer root file with LOD levels: MOHD's flags or'ed with `flags` and its numLod, GFID replaced.
    Bytes WithLevels(const Bytes& root, uint16_t flags, uint16_t numLod, const std::vector<uint32_t>& gfid, bool mgi2)
    {
        Bytes out;
        for (size_t at = 0; at + 8 <= root.size();)
        {
            uint32_t tag, size;
            std::memcpy(&tag, &root[at], 4), std::memcpy(&size, &root[at + 4], 4);
            Bytes data(root.begin() + static_cast<ptrdiff_t>(at + 8), root.begin() + static_cast<ptrdiff_t>(at + 8 + size));
            if (tag == Tag("MOHD"))
            {
                uint16_t f;
                std::memcpy(&f, &data[0x3C], 2);
                f = static_cast<uint16_t>(f | flags);
                std::memcpy(&data[0x3C], &f, 2), std::memcpy(&data[0x3E], &numLod, 2);
            }
            if (tag == Tag("GFID"))
                data.assign(reinterpret_cast<const uint8_t*>(gfid.data()), reinterpret_cast<const uint8_t*>(gfid.data() + gfid.size()));
            const uint32_t head[2] = {tag, static_cast<uint32_t>(data.size())};
            out.insert(out.end(), reinterpret_cast<const uint8_t*>(head), reinterpret_cast<const uint8_t*>(head) + 8);
            out.insert(out.end(), data.begin(), data.end());
            if (tag == Tag("GFID") && mgi2)
            {
                const uint32_t m[2] = {Tag("MGI2"), 16};
                const uint32_t records[4] = {0, 1, 0, 2};
                out.insert(out.end(), reinterpret_cast<const uint8_t*>(m), reinterpret_cast<const uint8_t*>(m) + 8);
                out.insert(out.end(), reinterpret_cast<const uint8_t*>(records), reinterpret_cast<const uint8_t*>(records) + 16);
            }
            at += 8 + size;
        }
        return out;
    }

    // The level groups' file layer: names to bytes, reads at once, async reads completed by hand.
    std::map<std::string, Bytes> g_levelFiles;
    std::string g_levelOpened;
    int32_t __cdecl LevelOpen(const char* name, void** file)
    {
        g_levelOpened = Lower(name);
        *file = reinterpret_cast<void*>(3);
        return 1;
    }
    /// The level store's own open (bind::OpenIfThere, lod/Store.cpp Load since 5c5c469): SFileOpenFile, what
    /// CMap::SafeOpen 0x007BD480 calls, once, the same open telling whether the file is there.
    int32_t __stdcall LevelOpenFile(const char* name, void** file)
    {
        const bool there = g_files.count(Lower(name)) != 0;
        if (there)
            g_levelOpened = Lower(name);
        *file = there ? reinterpret_cast<void*>(3) : nullptr;
        return there;
    }
    uint32_t __stdcall LevelSize(void*, uint32_t*)
    {
        const auto it = g_levelFiles.find(g_levelOpened);
        return it == g_levelFiles.end() ? 0 : static_cast<uint32_t>(it->second.size());
    }
    int32_t __cdecl LevelRead(const char* name, void*, void* out, uint32_t size)
    {
        const auto it = g_levelFiles.find(Lower(name));
        if (it != g_levelFiles.end())
            std::memcpy(out, it->second.data(), std::min<size_t>(size, it->second.size()));
        return 1;
    }
    CAsyncObject g_levelAsync;
    int g_cancels = 0;
    CAsyncObject* __cdecl LevelAsyncAlloc() { return &g_levelAsync; }
    void __cdecl LevelAsyncRead(CAsyncObject* object, int32_t)
    {
        const auto it = g_levelFiles.find(g_levelOpened);
        if (it != g_levelFiles.end())
            std::memcpy(object->m_buffer, it->second.data(), std::min<size_t>(object->m_size, it->second.size()));
    }
    void __cdecl LevelAsyncDestroy(void*) {}
    int32_t __cdecl LevelCancel(CAsyncObject*, void*) { ++g_cancels; return 1; }
    int g_freedBlocks = 0;
    void __fastcall LevelFreeVBB(void*, void*, VBBList_Block* block)
    {
        *block->m_listHead = nullptr;
        ++g_freedBlocks;
    }
    void* __stdcall LevelMemAlloc(size_t size, const char*, int32_t, uint32_t) { return std::malloc(size); }
    void __stdcall LevelMemFree(void* p, const char*, int32_t, uint32_t) { std::free(p); }

    /// The level groups' file layer and the client's group heap in place of the test's own file layer.
    void LevelLayer()
    {
        stock::Stub(off::CMap::SafeOpen, reinterpret_cast<const void*>(&LevelOpen));
        stock::Stub(off::SFileOpenFile, reinterpret_cast<const void*>(&LevelOpenFile));
        stock::Stub(off::SFileGetFileSize, reinterpret_cast<const void*>(&LevelSize));
        stock::Stub(off::CMap::SafeRead, reinterpret_cast<const void*>(&LevelRead));
        stock::Stub(off::AsyncFileReadAllocObject, reinterpret_cast<const void*>(&LevelAsyncAlloc));
        stock::Stub(off::AsyncFileReadObject, reinterpret_cast<const void*>(&LevelAsyncRead));
        stock::Stub(off::AsyncFileReadDestroyObject, reinterpret_cast<const void*>(&LevelAsyncDestroy));
        stock::Stub(off::AsyncFile::Cancel, reinterpret_cast<const void*>(&LevelCancel));
        stock::Stub(off::VBBList::FreeVBB, reinterpret_cast<const void*>(&LevelFreeVBB));
        stock::Stub(off::SMemAlloc, reinterpret_cast<const void*>(&LevelMemAlloc));
        stock::Stub(off::SMemFree, reinterpret_cast<const void*>(&LevelMemFree));
        groupheap::Install();
    }

    /// The file layer back as the rest of the test has it.
    void FileLayer()
    {
        stock::Stub(off::CMap::SafeOpen, reinterpret_cast<const void*>(&StubSafeOpen));
        stock::Stub(off::SFileOpenFile, reinterpret_cast<const void*>(&StubOpen));
        stock::Stub(off::SFileGetFileSize, reinterpret_cast<const void*>(&StubFileSize));
        stock::Stub(off::AsyncFileReadAllocObject, reinterpret_cast<const void*>(&StubAsyncAlloc));
        stock::Stub(off::AsyncFileReadObject, reinterpret_cast<const void*>(&StubAsyncRead));
        stock::Stub(off::SMemAlloc, reinterpret_cast<const void*>(&StubAlloc));
        stock::Stub(off::SMemFree, reinterpret_cast<const void*>(&StubFree));
    }

    /// A LOD level's group file: the box group as a newer client lays it out (or the client's own way), render only
    /// (no BSP), flagged 0x400, exterior as retail levels are.
    Bytes LevelFile(uint16_t portalStart, uint16_t portalCount, bool movx, Layout layout = Layout::Newer)
    {
        Bytes f = Swap(Swap(MakeBox(layout), "MOBN", "MZZN"), "MOBR", "MZZR");
        uint32_t flags;
        std::memcpy(&flags, &f[20 + 8], 4);
        flags = (flags & ~(0x1u | 0x2000u)) | 0x400 | 0x8;
        std::memcpy(&f[20 + 8], &flags, 4);
        std::memcpy(&f[20 + 0x24], &portalStart, 2), std::memcpy(&f[20 + 0x26], &portalCount, 2);
        return movx ? Swap(f, "MOVI", "MOVX") : f;
    }

    /// The level groups' lifetime: asked, read through the async path, made render only, held and released, their
    /// vertex buffers freed after 5 s unseen, freed 10 s after the last release; levels not drawable with their reason;
    /// the memory cap; a level freed while its read is in flight; every one freed with its root, no leak.
    void LodLifetime()
    {
        namespace lod = wxl_modern_wmo::lod;
        static const std::map<uint32_t, std::string> names = {
            {6000, "world\\wmo\\x\\life_000_lod1.wmo"}, {6001, "world\\wmo\\x\\life_001_lod1.wmo"},
            {7000, "world\\wmo\\x\\life_000_lod2.wmo"}, {7001, "world\\wmo\\x\\life_001_lod2.wmo"}};
        g_lodNames = &names;
        for (const auto& [id, name] : names)
            if (id != 7001)
                g_files.insert(name);
        g_levelFiles.clear();
        g_levelFiles[names.at(6000)] = LevelFile(0, 0, false);
        g_levelFiles[names.at(6001)] = LevelFile(0, 0, true);    // MOVX: not drawable
        g_levelFiles[names.at(7000)] = LevelFile(5, 3, false);   // a portal range past the root's (none)
        LevelLayer();

        Bytes rootFile = WithLevels(MakeNewerRoot(2), 0x10, 3, {5000, 5001, 6000, 6001, 7000, 7001}, false);
        static CMapObj root;
        std::memset(&root, 0, sizeof root);
        root.m_pWmoData = rootFile.data();
        root.m_wmoFileSize = static_cast<int32_t>(rootFile.size());
        std::strcpy(root.m_wmoName, "world\\wmo\\x\\life.wmo");
        InitList(root);
        native::CMapObj_Load(&root, nullptr);
        native::CMapObj_CreateMaterials(&root, nullptr);
        lod::Forget();
        const int liveBefore = groupheap::g_live;
        const uint32_t listBefore = [&] { uint32_t n = 0; for (auto* g = root.m_mapObjGroupList.m_terminator.m_next; !(reinterpret_cast<uintptr_t>(g) & 1); g = g->m_asyncLoadLink.m_next) ++n; return n; }();

        // Asked: read through the async path, nothing to draw until it completes.
        const lod::Hold first = lod::Acquire(&root, 0, 1);
        const lod::Level* l = lod::Find(&root, 0, 1);
        Check(first.held && !first.group && l && l->state == lod::LevelState::kLoading && l->group && l->group->m_asyncObjPtr == &g_levelAsync &&
                  g_levelAsync.m_userArg == l->group && lod::Now().live == 1 && lod::Now().residentBytes == g_levelFiles[names.at(6000)].size(),
              "a level asked: a group object of the client's heap, its file read through the async path, its bytes resident");
        reinterpret_cast<void(__cdecl*)(void*)>(g_levelAsync.m_userPostloadCallback)(g_levelAsync.m_userArg);
        const lod::Hold second = lod::Acquire(&root, 0, 1);
        CMapObjGroup* group = second.group;
        const uint32_t listAfter = [&] { uint32_t n = 0; for (auto* g = root.m_mapObjGroupList.m_terminator.m_next; !(reinterpret_cast<uintptr_t>(g) & 1); g = g->m_asyncLoadLink.m_next) ++n; return n; }();
        Check(l->state == lod::LevelState::kReady && group && (group->m_unkLoadedFlag & 1) && group->m_parent == &root &&
                  group->m_batchListCount == 2 && group->m_cAaBspNodePtr1.m_nNodes == 1 && group->m_cAaBspNodePtr1.m_nNodeFaceIndices == 0 && !group->m_doodadRefList && !group->m_liquidType &&
                  !(group->m_flags & (0x1 | 0x800 | 0x1000)) && listAfter == listBefore && lod::Now().made == 1 && l->refs == 2,
              "the read completed: made render only (a BSP of one empty leaf, no doodads or liquid), never in the root's group list, held twice");

        // Released: its vertex buffers freed after 5 s unseen, the group 10 s after the last release.
        static VBBList_Block block;
        block.m_listHead = &group->m_vertsBlock;
        group->m_vertsBlock = &block;
        lod::Release(&root, 0, 1);
        lod::Release(&root, 0, 1);
        lod::Tick(6.0f);
        Check(!group->m_vertsBlock && g_freedBlocks == 1 && lod::Now().vertexBuffersFreed == 1 && lod::Now().live == 1,
              "unseen 6 s: its vertex buffers back to the client's list (the block's back pointer cleared), the group kept");
        lod::Tick(5.0f);
        Check(!lod::Find(&root, 0, 1) && lod::Now().live == 0 && lod::Now().freed == 1 && lod::Now().residentBytes == 0 &&
                  groupheap::g_live == liveBefore,
              "released 11 s: the group freed back to the client's heap, its bytes no longer resident");

        // Not drawable: 32-bit indices, a portal range past the root's, a file not in the archives; asked again, not read again.
        const lod::Hold movx = lod::Acquire(&root, 1, 1, true);
        const lod::Hold portals = lod::Acquire(&root, 0, 2, true);
        const lod::Hold absent = lod::Acquire(&root, 1, 2, true);
        const int madeBefore = groupheap::g_made;
        const lod::Hold again = lod::Acquire(&root, 1, 1, true);
        const lod::Counters c = lod::Now();
        Check(!movx.held && !portals.held && !absent.held && !again.held && c.movx == 1 && c.portals == 1 && c.files == 1 &&
                  c.notDrawable == 3 && groupheap::g_made == madeBefore && c.live == 0 && c.residentBytes == 0 &&
                  std::string(lod::Find(&root, 1, 1)->why) == "32-bit indices (MOVX)",
              "levels not drawable: MOVX, a portal range past the root's, a file not in the archives; their base kept, not read again");

        // An interior level without vertex colours (lit by them alone: black) is not drawable; with them it is made.
        for (const bool colours : {false, true}) {
            Bytes interior = LevelFile(0, 0, false, colours ? Layout::Client : Layout::Newer);
            uint32_t flags;
            std::memcpy(&flags, &interior[20 + 8], 4);
            flags = (flags | 0x2000) & ~0x8u;
            std::memcpy(&interior[20 + 8], &flags, 4);
            g_levelFiles[names.at(6000)] = interior;
            lod::Forget();
            const lod::Hold h = lod::Acquire(&root, 0, 1, true);
            const lod::Level* level = lod::Find(&root, 0, 1);
            Check(colours ? (h.held && level->state == lod::LevelState::kReady)
                          : (!h.held && level->state == lod::LevelState::kNotDrawable && std::string(level->why) == "interior without vertex colours"),
                  colours ? "an interior level with its vertex colours: made" : "an interior level without vertex colours: not drawable, its base kept");
        }
        lod::Forget();
        g_levelFiles[names.at(6000)] = LevelFile(0, 0, false);

        // The memory cap: nothing loads past it.
        ModernWmoLodSettings tight;
        tight.LodMemoryMB = 0;
        lod::Configure(tight, true);
        lod::Forget();
        const lod::Hold capped = lod::Acquire(&root, 0, 1);
        Check(!capped.held && lod::Now().budget == 1 && !lod::Find(&root, 0, 1), "past the memory cap: not read, the base draws, asked again later");
        lod::Configure(ModernWmoLodSettings{}, true);

        // Freed while its read is in flight, and with its root.
        const lod::Hold flying = lod::Acquire(&root, 0, 1);
        const int cancels = g_cancels;
        lod::ReleaseRoot(&root);
        Check(flying.held && g_cancels == cancels + 1 && !lod::Find(&root, 0, 1) && lod::Now().live == 0 && lod::Now().residentBytes == 0 &&
                  groupheap::g_live == liveBefore,
              "a level freed with its root while its read is in flight: the read cancelled, no group object left");
        lod::Acquire(&root, 0, 1, true);
        lod::ReleaseRoot(&root);
        Check(lod::Now().live == 0 && groupheap::g_live == liveBefore, "a held level freed with its root, no leak");
        lod::Forget();
        bind::ReleaseRoot(&root);
        g_lodNames = nullptr;
        FileLayer();
    }

    /// A newer root's LOD levels from MOHD and GFID: level-major entries, zero ids, names and files, a GFID shorter
    /// than numLod, MGI2 counted.
    void LodLevels()
    {
        // Two groups, numLod 3: base 5000 5001, level 1 6000 (group 0) and none (group 1), level 2 7000 and 7001.
        g_files.insert("world\\wmo\\x\\levels_000_lod1.wmo");
        g_files.insert("world\\wmo\\x\\levels_000_lod2.wmo");
        static const std::map<uint32_t, std::string> lodNames = {{6000, "world\\wmo\\x\\levels_000_lod1.wmo"},
                                                                 {7000, "world\\wmo\\x\\levels_000_lod2.wmo"},
                                                                 {7001, "world\\wmo\\x\\levels_001_lod2.wmo"}};
        g_lodNames = &lodNames;
        Bytes rootFile = WithLevels(MakeNewerRoot(2), 0x10, 3, {5000, 5001, 6000, 0, 7000, 7001}, true);
        static CMapObj root;
        std::memset(&root, 0, sizeof root);
        root.m_pWmoData = rootFile.data();
        root.m_wmoFileSize = static_cast<int32_t>(rootFile.size());
        std::strcpy(root.m_wmoName, "world\\wmo\\x\\levels.wmo");
        InitList(root);
        const bind::Counts was = bind::GetCounts();
        native::CMapObj_Load(&root, nullptr);
        const bind::RootSide* side = bind::SideOf(&root);
        const bind::Counts& now = bind::GetCounts();
        Check(side && side->lodFlag && side->groups == 2 && wxl_modern_wmo::lod::LevelCount(*side) == 3,
              "a root with MOHD 0x10 and numLod 3: three levels (the base included), two groups");
        Check(side && wxl_modern_wmo::lod::FileId(*side, 0, 1) == 6000 && wxl_modern_wmo::lod::FileId(*side, 1, 1) == 0 &&
                  wxl_modern_wmo::lod::FileId(*side, 1, 2) == 7001 && wxl_modern_wmo::lod::FileId(*side, 1, 3) == 0 &&
                  wxl_modern_wmo::lod::FileMask(*side, 0) == 0b111 && wxl_modern_wmo::lod::FileMask(*side, 1) == 0b101,
              "GFID read level-major: a zero id is no file at that level");
        Check(now.lodRoots == was.lodRoots + 1 && now.lodFiles == was.lodFiles + 3 && now.lodNoFile == was.lodNoFile + 1 &&
                  now.lodGroupInfo2 == was.lodGroupInfo2 + 1 && side && side->groupInfo2Count == 2,
              "the root's levels counted: 3 level files, 1 zero entry, MGI2 read (2 records) and counted");
        char name[wxl_modern_wmo::bind::kNameSize];
        using wxl_modern_wmo::lod::FileState;
        const FileState present = wxl_modern_wmo::lod::Resolve(*side, 0, 1, name);
        const bool presentName = std::string(name) == "world\\wmo\\x\\levels_000_lod1.wmo";
        Check(present == FileState::kPresent && presentName && wxl_modern_wmo::lod::Resolve(*side, 1, 1, name) == FileState::kNone &&
                  wxl_modern_wmo::lod::Resolve(*side, 1, 2, name) == FileState::kAbsent,
              "a level's file: named and in the archives, no file (zero id), or named and absent");
        bind::ReleaseRoot(&root);

        // numLod past what GFID holds: the whole levels it holds; no LOD flag: the base only.
        Bytes shortFile = WithLevels(MakeNewerRoot(2), 0x10, 4, {5000, 5001, 6000, 0, 7000}, false);
        std::memset(&root, 0, sizeof root);
        root.m_pWmoData = shortFile.data();
        root.m_wmoFileSize = static_cast<int32_t>(shortFile.size());
        InitList(root);
        const uint32_t shortBefore = bind::GetCounts().lodShortGfid;
        native::CMapObj_Load(&root, nullptr);
        side = bind::SideOf(&root);
        Check(side && side->levels == 2 && bind::GetCounts().lodShortGfid == shortBefore + 1,
              "numLod 4 over a GFID of two whole levels and a half: two levels kept, the root counted");
        bind::ReleaseRoot(&root);
        Bytes plain = WithLevels(MakeNewerRoot(2), 0, 3, {5000, 5001, 6000, 0, 7000, 7001}, false);
        std::memset(&root, 0, sizeof root);
        root.m_pWmoData = plain.data();
        root.m_wmoFileSize = static_cast<int32_t>(plain.size());
        InitList(root);
        native::CMapObj_Load(&root, nullptr);
        side = bind::SideOf(&root);
        Check(side && side->levels == 1, "numLod without MOHD 0x10: the base only");
        bind::ReleaseRoot(&root);
        g_lodNames = nullptr;
    }
