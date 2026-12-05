// SPDX-License-Identifier: GPL-3.0-or-later
// The native test's CMapObj::CreateRefs beside Wow.exe's own, called by address on two identical sets (a root, a group
// and its MODR list, a placement and its group), CMap::CreateDoodadDef and CMap::AllocBaseObjLink stubbed with a pool
// for each set: the calls, the placement group's link list, each link's group, each doodad's flags and light scale,
// the placement group's flags. Then the case where ours means to differ (a newer root's doodads by MODI), alone.
// Part of NativeStockTest.cpp: inside its anonymous namespace, after CleanroomRootTest.inl.

    using RefsFn = void(__cdecl*)(CMapObj*, CMapObjGroup*, CMapObjDef*, CMapObjDefGroup*);
    using LinkList = TSList_CMapBaseObjLink_TSGetExplicitLink_CMapBaseObjLink;

    /// One call of the stubbed services, its pointers as places in its set.
    struct RefsCall
    {
        int kind = 0;              ///< 0: CreateDoodadDef, 1: AllocBaseObjLink
        uint32_t ref = 0;
        intptr_t record = 0;       ///< the MODD record's offset in the root's file
        std::string name;
        uint32_t key = 0;
        intptr_t matrix = 0;       ///< the matrix's offset in the placement
        uint32_t extraSet = 0;
        int32_t doodad = -1;       ///< AllocBaseObjLink's doodad, as its pool index
        bool operator==(const RefsCall&) const = default;
    };

    /// Everything one CreateRefs reads and writes, and the pools its stubs hand out.
    struct RefsSet
    {
        static constexpr uint32_t kPool = 24;
        Bytes file;
        CMapObj root;
        CMapObjGroup group;
        CMapObjDef def;
        CMapObjDefGroup defGroup;
        std::vector<uint16_t> modr;
        CMapDoodadDef doodads[kPool];
        uint32_t doodadRefs[kPool], doodadKeys[kPool];
        uint32_t doodadsUsed = 0;
        CMapBaseObjLink links[kPool];
        uint32_t linksUsed = 0;
        uint32_t startFlags = 0;       ///< a new doodad's flags
        uint32_t linkedLinks = 0;      ///< the first links handed out as they are, still in `elsewhere`
        LinkList elsewhere;            ///< another list those links sit in
        CMapBaseObjLink outsiders[3];  ///< links in the lists before the call (not from the pool)
        std::vector<RefsCall> calls;
    };

    RefsSet g_refsSets[2];
    RefsSet* g_refsSet = nullptr;

    int32_t PoolIndex(const RefsSet& s, const CMapDoodadDef* doodad)
    {
        for (uint32_t i = 0; i < RefsSet::kPool; ++i)
            if (doodad == &s.doodads[i])
                return static_cast<int32_t>(i);
        return -1;
    }

    /// A list node as a place in its set: the pool's links 0 on, the outsiders 100 on, anything else -1.
    int32_t LinkIndex(const RefsSet& s, uintptr_t node)
    {
        for (uint32_t i = 0; i < RefsSet::kPool; ++i)
            if (node == reinterpret_cast<uintptr_t>(&s.links[i]))
                return static_cast<int32_t>(i);
        for (uint32_t i = 0; i < 3; ++i)
            if (node == reinterpret_cast<uintptr_t>(&s.outsiders[i]))
                return static_cast<int32_t>(100 + i);
        return -1;
    }

    CMapDoodadDef* __cdecl RefsCreateDoodadDef(uint32_t ref, SMODoodadDef* record, char* name, uint32_t key, C44Matrix* matrix,
                                               uint16_t extraSet)
    {
        RefsSet& s = *g_refsSet;
        RefsCall call;
        call.ref = ref;
        call.record = reinterpret_cast<intptr_t>(record) - reinterpret_cast<intptr_t>(s.file.data());
        call.name = name;
        call.key = key;
        call.matrix = reinterpret_cast<intptr_t>(matrix) - reinterpret_cast<intptr_t>(&s.def);
        call.extraSet = extraSet;
        s.calls.push_back(call);
        // The same doodad for the same reference and key, as the client's hash of doodads gives it.
        for (uint32_t i = 0; i < s.doodadsUsed; ++i)
            if (s.doodadRefs[i] == ref && s.doodadKeys[i] == key)
                return &s.doodads[i];
        const uint32_t i = s.doodadsUsed < RefsSet::kPool ? s.doodadsUsed++ : RefsSet::kPool - 1;
        CMapDoodadDef& doodad = s.doodads[i];
        std::memset(&doodad, 0, sizeof doodad);
        std::memcpy(&doodad.m_flags, &s.startFlags, 4);
        doodad.m_diffuseLightScale = 0.25f;
        s.doodadRefs[i] = ref, s.doodadKeys[i] = key;
        return &doodad;
    }

    CMapBaseObjLink* __cdecl RefsAllocLink(CMapDoodadDef* doodad)
    {
        RefsSet& s = *g_refsSet;
        RefsCall call;
        call.kind = 1;
        call.doodad = PoolIndex(s, doodad);
        s.calls.push_back(call);
        CMapBaseObjLink* link = &s.links[s.linksUsed % RefsSet::kPool];
        if (s.linksUsed >= s.linkedLinks)
            std::memset(link, 0, sizeof *link);
        ++s.linksUsed;
        return link;
    }

    /// A list as the client's constructors leave it: links at m_refLink, an empty terminator.
    void EmptyList(LinkList& list)
    {
        list.m_linkoffset = offsetof(CMapBaseObjLink, m_refLink);
        list.m_terminator.m_prevLink = &list.m_terminator;
        list.m_terminator.m_next = reinterpret_cast<CMapBaseObjLink*>(reinterpret_cast<uintptr_t>(&list.m_terminator) | 1);
    }

    /// An unlinked node put last, for the lists a case starts with.
    void PushBack(LinkList& list, CMapBaseObjLink* node)
    {
        TSLink_CMapBaseObjLink* link = &node->m_refLink;
        TSLink_CMapBaseObjLink* last = list.m_terminator.m_prevLink;
        link->m_prevLink = last;
        link->m_next = last->m_next;
        last->m_next = node;
        list.m_terminator.m_prevLink = link;
    }

    /// A list's nodes from the terminator forward, a separator, then backward (-2: back at the terminator, -4: a null
    /// link; 64 steps at most each way).
    std::vector<int32_t> ListOrder(const RefsSet& s, const LinkList& list)
    {
        std::vector<int32_t> out;
        const auto terminator = reinterpret_cast<uintptr_t>(&list.m_terminator);
        const TSLink_CMapBaseObjLink* link = &list.m_terminator;
        for (int step = 0; step < 64; ++step)
        {
            const auto next = reinterpret_cast<uintptr_t>(link->m_next);
            if (!next || (next & 1))
            {
                out.push_back(next == (terminator | 1) ? -2 : -4);
                break;
            }
            out.push_back(LinkIndex(s, next));
            link = reinterpret_cast<const TSLink_CMapBaseObjLink*>(next + list.m_linkoffset);
        }
        out.push_back(-10);
        link = list.m_terminator.m_prevLink;
        for (int step = 0; step < 64; ++step)
        {
            if (!link || link == &list.m_terminator)
            {
                out.push_back(link ? -2 : -4);
                break;
            }
            out.push_back(LinkIndex(s, reinterpret_cast<uintptr_t>(link) - list.m_linkoffset));
            link = link->m_prevLink;
        }
        return out;
    }

    /// What a set's call left, comparable between the sets.
    struct RefsResult
    {
        std::vector<RefsCall> calls;
        std::vector<int32_t> list, elsewhere, groups;
        std::vector<uint32_t> doodadFlags, scales;
        uint32_t groupFlags = 0, doodads = 0, links = 0;
        bool operator==(const RefsResult&) const = default;
    };

    RefsResult ResultOf(const RefsSet& s)
    {
        RefsResult r;
        r.calls = s.calls;
        r.list = ListOrder(s, s.defGroup.m_doodadDefLinkList);
        r.elsewhere = ListOrder(s, s.elsewhere);
        const auto groupOf = [&](const CMapBaseObjLink& link) {
            return link.m_ref == static_cast<const CMapBaseObj*>(&s.defGroup) ? 1 : link.m_ref ? -1 : 0;
        };
        for (uint32_t i = 0; i < std::min(s.linksUsed, RefsSet::kPool); ++i)
            r.groups.push_back(groupOf(s.links[i]));
        for (const CMapBaseObjLink& link : s.outsiders)
            r.groups.push_back(groupOf(link));
        for (uint32_t i = 0; i < s.doodadsUsed; ++i)
        {
            uint32_t flags, scale;
            std::memcpy(&flags, &s.doodads[i].m_flags, 4);
            std::memcpy(&scale, &s.doodads[i].m_diffuseLightScale, 4);
            r.doodadFlags.push_back(flags), r.scales.push_back(scale);
        }
        std::memcpy(&r.groupFlags, &s.defGroup.m_flags, 4);
        r.doodads = s.doodadsUsed, r.links = s.linksUsed;
        return r;
    }

    /// A case: the MODR list, the root's groups loaded or not, the placement's sets, its group interior or not, the
    /// doodads' first flags, the outsiders already in the group's list, the links handed out still in another list.
    struct RefsSetup
    {
        std::vector<uint16_t> modr;
        int32_t loaded = 1;
        int32_t doodadSet = 1;
        uint16_t overrides[3] = {2, 0, 0};
        bool interior = false;
        uint32_t startFlags = 0;
        uint32_t populated = 0;
        uint32_t linked = 0;
    };

    /// MakeRoot's, with four doodad sets (references 0-1, 2-3, 4-5, 6; 7 in none) over eight MODD records, each naming
    /// one of four MODN names, a flag byte above the name index.
    Bytes RefsRoot()
    {
        RootParts parts = SplitRoot(MakeRoot(true, false, false, 2));
        Bytes mods(32 * 4, 0);
        const uint32_t sets[4][2] = {{0, 2}, {2, 2}, {4, 2}, {6, 1}};
        for (size_t i = 0; i < 4; ++i)
            std::memcpy(&mods[32 * i + 0x14], sets[i], 8);
        Data(parts, "MODS") = mods;
        const char names[] = "a.m2\0b.m2\0c.m2\0d.m2";
        Data(parts, "MODN") = Bytes(names, names + sizeof names);
        Bytes modd = Fill(40 * 8, 8);
        for (uint32_t i = 0; i < 8; ++i)
        {
            const uint32_t flags = 5 * (i % 4) | (0x11u * i) << 24;
            std::memcpy(&modd[40 * i], &flags, 4);
        }
        Data(parts, "MODD") = modd;
        return JoinRoot(parts);
    }

    void PrepareRefs(RefsSet& s, const Bytes& file, const RefsSetup& c)
    {
        s.file = file;
        std::memset(&s.root, 0, sizeof s.root), std::memset(&s.group, 0, sizeof s.group);
        std::memset(&s.def, 0, sizeof s.def), std::memset(&s.defGroup, 0, sizeof s.defGroup);
        std::memset(s.doodads, 0, sizeof s.doodads), std::memset(s.links, 0, sizeof s.links);
        std::memset(s.outsiders, 0, sizeof s.outsiders);
        s.root.m_pWmoData = s.file.data();
        s.root.m_wmoFileSize = static_cast<int32_t>(s.file.size());
        std::strcpy(s.root.m_wmoName, "world\\wmo\\x\\refs.wmo");
        native::CMapObj_Load(&s.root, nullptr);
        s.root.m_isGroupLoaded = c.loaded;
        s.modr = c.modr;
        s.group.m_doodadRefList = s.modr.empty() ? nullptr : s.modr.data();
        s.group.m_doodadRefListCount = static_cast<int32_t>(s.modr.size());
        s.def.m_doodadSet = c.doodadSet;
        std::memcpy(s.def.m_doodadSetOverrides, c.overrides, sizeof c.overrides);
        s.def.m_hashval = 0x1234;
        s.defGroup.m_flags = static_cast<MapObjFlag>(0x80 | (c.interior ? MAPOBJ_FLAG_INTERIOR : 0));
        EmptyList(s.defGroup.m_doodadDefLinkList);
        EmptyList(s.elsewhere);
        for (uint32_t i = 0; i < c.populated && i < 2; ++i)
            PushBack(s.defGroup.m_doodadDefLinkList, &s.outsiders[i]);
        for (uint32_t i = 0; i < c.linked; ++i)
            PushBack(s.elsewhere, &s.links[i]);
        if (c.linked)
            PushBack(s.elsewhere, &s.outsiders[2]);
        s.linkedLinks = c.linked, s.startFlags = c.startFlags;
        s.doodadsUsed = 0, s.linksUsed = 0;
        s.calls.clear();
    }

    /// The bytes of what CreateRefs must leave as they are: the root, the group, the placement, the root's file.
    Bytes Untouched(const RefsSet& s)
    {
        Bytes out = s.file;
        const auto add = [&](const void* p, size_t n) { out.insert(out.end(), static_cast<const uint8_t*>(p), static_cast<const uint8_t*>(p) + n); };
        add(&s.root, sizeof s.root), add(&s.group, sizeof s.group), add(&s.def, sizeof s.def);
        return out;
    }

    void CleanroomRefs()
    {
        namespace doodads = wxl_modern_wmo::lod::doodads;
        stock::Unstub(off::CMapObj::CreateRefs);
        stock::Unstub(off::CMap::CreateDoodadDef_7BEF40);
        stock::Unstub(off::CMap::AllocBaseObjLink);
        stock::Stub(off::CMap::CreateDoodadDef_7BEF40, reinterpret_cast<const void*>(&RefsCreateDoodadDef));
        stock::Stub(off::CMap::AllocBaseObjLink, reinterpret_cast<const void*>(&RefsAllocLink));
        doodads::Configure(false, 1);
        const auto client = reinterpret_cast<RefsFn>(off::CMapObj::CreateRefs);
        const Bytes file = RefsRoot();
        const std::vector<uint16_t> base = {0, 2, 4, 6, 7, 9, 3, 2, 5, 1};   // 9: past MODD; 2 twice
        const std::vector<uint16_t> inMODD = {0, 1, 2, 3, 4, 5, 6, 7, 2};
        struct Named
        {
            const char* what;
            RefsSetup setup;
        };
        const Named cases[] = {
            {"an exterior group, set 1, extra set 2", {base, 1, 1, {2, 0, 0}, false}},
            {"an interior group", {base, 1, 1, {2, 0, 0}, true}},
            {"extra sets 3 (twice) and 2", {base, 1, 1, {3, 3, 2}, true}},
            {"no extra set (zeros)", {base, 1, 1, {0, 0, 0}, false}},
            {"placement set 0, extra sets 2 and 3", {base, 1, 0, {2, 3, 0}, true}},
            {"doodads exterior before", {base, 1, 1, {2, 0, 0}, true, MAPOBJ_FLAG_EXTERIOR | 0x100}},
            {"doodads interior before, an exterior group", {base, 1, 1, {2, 0, 0}, false, MAPOBJ_FLAG_INTERIOR | 0x40}},
            {"a list holding two links", {base, 1, 1, {2, 0, 0}, true, 0, 2}},
            {"links handed out still in another list", {{4, 0, 2, 5}, 1, 1, {2, 0, 0}, false, 0, 1, 2}},
            {"groups not loaded", {base, 0, 1, {2, 0, 0}, false}},
            {"groups not loaded, placement set -1", {inMODD, 0, -1, {2, 0, 0}, true}},
            {"groups loaded, placement set -1 (reference 7 in no set)", {inMODD, 1, -1, {2, 0, 0}, false}},
            {"an empty MODR", {{}, 1, 1, {2, 0, 0}, false}},
        };
        bool same = true, untouched = true;
        for (const Named& c : cases)
        {
            RefsSet& a = g_refsSets[0];
            RefsSet& b = g_refsSets[1];
            PrepareRefs(a, file, c.setup), PrepareRefs(b, file, c.setup);
            const Bytes beforeA = Untouched(a), beforeB = Untouched(b);
            g_refsSet = &a;
            client(&a.root, &a.group, &a.def, &a.defGroup);
            g_refsSet = &b;
            native::CMapObj_CreateRefs(&b.root, &b.group, &b.def, &b.defGroup);
            const RefsResult ra = ResultOf(a), rb = ResultOf(b);
            const bool agree = ra == rb;
            const bool kept = Untouched(a) == beforeA && Untouched(b) == beforeB;
            if (!agree || !kept)
                std::printf("  CreateRefs differs (%s): calls %zu / %zu, list %zu / %zu, doodads %u / %u, group flags 0x%X / 0x%X, "
                            "nothing else written %d\n", c.what, ra.calls.size(), rb.calls.size(), ra.list.size(), rb.list.size(),
                            ra.doodads, rb.doodads, ra.groupFlags, rb.groupFlags, kept);
            same = agree && same, untouched = kept && untouched;
        }
        Check(same, "CMapObj::CreateRefs: Wow.exe's calls, link list, links' group, doodad flags and light scale and group flags "
                    "(sets 0, the placement's, extra and none, past MODD, groups loaded or not, interior or not, lists filled, "
                    "a link relinked)");
        Check(untouched, "CMapObj::CreateRefs writes neither the root, its file, the group nor the placement, as Wow.exe");

        // Where ours means to differ: a newer root's doodads by MODI (2001 placed, 2002 absent, 2003 an M3 model).
        bind::SetNameSource(&FakeNames);
        g_files.insert("world\\doodad.m2"), g_files.insert("world\\new.m3");
        RefsSet& n = g_refsSets[1];
        PrepareRefs(n, MakeNewerRoot(2), RefsSetup{{0, 1, 2}, 1, 0, {0, 0, 0}, false});
        g_refsSet = &n;
        native::CMapObj_CreateRefs(&n.root, &n.group, &n.def, &n.defGroup);
        uint32_t groupFlags;
        std::memcpy(&groupFlags, &n.defGroup.m_flags, 4);
        Check(bind::SideOf(&n.root) && n.calls.size() == 2 && n.calls[0].name == "world\\doodad.m2" && n.calls[0].ref == 0 &&
                  n.calls[1].kind == 1 && (groupFlags & MAPOBJ_FLAG_REFS_CREATED) && ListOrder(n, n.defGroup.m_doodadDefLinkList).front() == 0,
              "CreateRefs on a newer root: its doodad named by MODI placed and linked, the absent and M3 ones skipped, the group done");
        bind::ReleaseRoot(&n.root);

        g_refsSet = nullptr;
        doodads::Configure(false, 64);
        stock::Unstub(off::CMap::CreateDoodadDef_7BEF40);
        stock::Unstub(off::CMap::AllocBaseObjLink);
        stock::Stub(off::CMap::CreateDoodadDef_7BEF40, reinterpret_cast<const void*>(&StubCreateDoodadDef));
        stock::Stub(off::CMap::AllocBaseObjLink, reinterpret_cast<const void*>(&StubAllocLink));
    }
