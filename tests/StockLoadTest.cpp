// SPDX-License-Identifier: GPL-3.0-or-later
// The generated map object parse functions against Wow.exe's own: on files of the client's layout made up here,
// and on every stock root and group of a folder ($WXL_STOCK_WMO, skipped without).

#include "Check.hpp"
#include "WmoFixture.hpp"
#include "StockImage.hpp"
#include "gen/Types.gen.hpp"

#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/formats/Chunks.hpp"

#include "wxl/corpus/Corpus.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace wxl_modern_wmo::gen
{
    void __fastcall CMapObj_Load(CMapObj* self, void* edx);
    void __fastcall CMapObj_CreateMaterials(CMapObj* self, void* edx);
    void __fastcall CMapObjGroup_CreateDataPointers(CMapObjGroup* self, void* edx, SIffChunk* dataChunk);
    void __fastcall CMapObjGroup_CreateOptionalDataPointers(CMapObjGroup* self, void* edx, SIffChunk* dataChunk);
    void __fastcall CMapObjGroup_FixColorVertexAlpha(CMapObjGroup* self, void* edx);
    int32_t __fastcall CMapObj_GetDoodadSet(CMapObj* self, void* edx, uint32_t index);
    CMapObjGroup* __fastcall CMapObj_AttenTransVerts(CMapObj* self, void* edx, CMapObjGroup* group);
}

namespace
{
    namespace stock = wxl::stock;
    namespace off = wxl::offsets;
    using namespace wxl_modern_wmo::gen;
    using test::Check;
    using wxl::formats::Tag;

    using namespace fixture;

    // The liquid set-up of a group reads the client's databases and pools: stubbed alike for both bodies.
    int32_t __fastcall StubGetLiquidType(CMapObjGroup*, void*, uint32_t groupLiquid) { return static_cast<int32_t>(groupLiquid) + 100; }
    int32_t __fastcall StubFindLiquidType(CMapObjGroup*, void*) { return 7; }
    void __cdecl StubAllocVertArray(void* out, uint32_t) { *static_cast<void**>(out) = nullptr; }
    void __fastcall StubGenLiquidVerts(CMapObjGroup*, void*) {}

    bool RootsAgree(const Bytes& file, CMapObj& a, CMapObj& b, Bytes& fa, Bytes& fb)
    {
        fa = file, fb = file;
        std::memset(&a, 0, sizeof a);
        std::memset(&b, 0, sizeof b);
        a.m_pWmoData = fa.data(), b.m_pWmoData = fb.data();
        a.m_wmoFileSize = b.m_wmoFileSize = static_cast<int32_t>(file.size());
        reinterpret_cast<void(__fastcall*)(CMapObj*, void*)>(off::CMapObj::Load)(&a, nullptr);
        CMapObj_Load(&b, nullptr);
        bool same = fa == fb && SameFields(&a, &b, sizeof a, fa, fb);
        reinterpret_cast<void(__fastcall*)(CMapObj*, void*)>(off::CMapObj::CreateMaterials)(&a, nullptr);
        CMapObj_CreateMaterials(&b, nullptr);
        return same && fa == fb && SameFields(&a, &b, sizeof a, fa, fb);
    }

    void Roots()
    {
        static CMapObj a, b;
        Bytes fa, fb;
        Check(RootsAgree(MakeRoot(true, false, false, 2), a, b, fa, fb), "CMapObj::Load and CreateMaterials: the same fields, buffer and materials");
        Check(RootsAgree(MakeRoot(false, true, false, 3), a, b, fa, fb) && !b.m_skybox && b.m_portalList[0].m_plane.d == 800000.0f,
              "the same without a skybox (group flags cleared) and with a NaN portal plane (replaced)");
        Check(RootsAgree(MakeRoot(true, false, true, 1), a, b, fa, fb) && b.m_convexVolumePlaneCount == 3,
              "the same with convex volume planes after MFOG");
        bool sets = true;
        for (uint32_t i = 0; i < 7; ++i)
            sets = sets && reinterpret_cast<int32_t(__fastcall*)(CMapObj*, void*, uint32_t)>(off::CMapObj::GetDoodadSet)(&a, nullptr, i) ==
                               CMapObj_GetDoodadSet(&b, nullptr, i);
        a.m_isGroupLoaded = b.m_isGroupLoaded = 1;
        for (uint32_t i = 0; i < 7; ++i)
            sets = sets && reinterpret_cast<int32_t(__fastcall*)(CMapObj*, void*, uint32_t)>(off::CMapObj::GetDoodadSet)(&a, nullptr, i) ==
                               CMapObj_GetDoodadSet(&b, nullptr, i);
        Check(sets, "CMapObj::GetDoodadSet: the same set for every doodad, loaded or not");
    }

    /// The group's data pointers through Wow.exe and through the baseline, from the chunk after the header.
    bool GroupsAgree(const Bytes& file, CMapObj* parent, bool optionalOnly = false)
    {
        Bytes fa = file, fb = file;
        static CMapObjGroup a, b;
        std::memset(&a, 0, sizeof a);
        std::memset(&b, 0, sizeof b);
        std::memcpy(&a.m_flags, &file[20 + 8], 4);
        b.m_flags = a.m_flags;
        a.m_parent = b.m_parent = parent;
        a.m_filePtr = fa.data(), b.m_filePtr = fb.data();
        a.m_fileSize = b.m_fileSize = static_cast<int32_t>(file.size());
        auto* ca = reinterpret_cast<SIffChunk*>(fa.data() + 20 + 0x44);
        auto* cb = reinterpret_cast<SIffChunk*>(fb.data() + 20 + 0x44);
        if (optionalOnly)
        {
            reinterpret_cast<void(__fastcall*)(CMapObjGroup*, void*, SIffChunk*)>(off::CMapObjGroup::CreateOptionalDataPointers)(&a, nullptr, ca);
            CMapObjGroup_CreateOptionalDataPointers(&b, nullptr, cb);
        }
        else
        {
            reinterpret_cast<void(__fastcall*)(CMapObjGroup*, void*, SIffChunk*)>(off::CMapObjGroup::CreateDataPointers)(&a, nullptr, ca);
            CMapObjGroup_CreateDataPointers(&b, nullptr, cb);
        }
        return fa == fb && SameFields(&a, &b, sizeof a, fa, fb);
    }

    void Groups()
    {
        static CMapObj parent;
        static SMOHeader header;
        std::memset(&parent, 0, sizeof parent);
        parent.m_header = &header;
        struct Case { uint32_t flags; uint32_t rootFlags; const char* what; };
        const Case cases[] = {
            {0x0, 0, "CMapObjGroup::CreateDataPointers: the same fields with no optional chunk"},
            {0x200 | 0x800, 0, "the same with light and doodad refs"},
            {0x1, 0, "the same with a BSP (the client's tree set-up)"},
            {0x4, 0, "the same with vertex colours, fixed by the client's alpha fix (colours equal)"},
            {0x4, 0x8, "the same with vertex colours the root says not to fix"},
            {0x1000, 0, "the same with a liquid (liquid type and vertices stubbed alike)"},
            {0x2000000 | 0x1000000 | 0x4, 0, "the same with a second set of texture coordinates and colours"},
            {0x1 | 0x4 | 0x200 | 0x800 | 0x1000 | 0x2000000 | 0x1000000, 0, "the same with every optional chunk"},
        };
        for (const Case& c : cases)
        {
            header.m_flags = static_cast<decltype(header.m_flags)>(c.rootFlags);
            Check(GroupsAgree(MakeGroup(c.flags, 6), &parent), c.what);
        }
        header.m_flags = 0;
        Check(GroupsAgree(MakeGroup(0x0, 6), &parent, true), "CMapObjGroup::CreateOptionalDataPointers alone: the same");
    }

    void Colors()
    {
        static CMapObjGroup a, b;
        std::memset(&a, 0, sizeof a);
        std::memset(&b, 0, sizeof b);
        Bytes ca = Fill(4 * 64, 13), cb = ca;
        SMOBatch batch{};
        batch.m_vertexEnd = 20;
        a.m_batchList = b.m_batchList = &batch;
        a.m_colorVertexListSize = b.m_colorVertexListSize = 64;
        a.m_colorVertexList = reinterpret_cast<CImVector*>(ca.data());
        b.m_colorVertexList = reinterpret_cast<CImVector*>(cb.data());
        bool same = true;
        for (uint16_t trans : {0, 1})
        {
            a.m_transparencyBatchesCount = b.m_transparencyBatchesCount = trans;
            reinterpret_cast<void(__fastcall*)(CMapObjGroup*, void*)>(off::CMapObjGroup::FixColorVertexAlpha)(&a, nullptr);
            CMapObjGroup_FixColorVertexAlpha(&b, nullptr);
            same = same && ca == cb;
        }
        Check(same, "CMapObjGroup::FixColorVertexAlpha: the same colours, with and without transparent batches");
    }

    void Attenuation()
    {
        static CMapObj root;
        static CMapObjGroup a, b;
        std::memset(&root, 0, sizeof root);
        Bytes file = MakeRoot(true, false, false, 2);
        Bytes rf = file;
        root.m_pWmoData = rf.data();
        root.m_wmoFileSize = static_cast<int32_t>(rf.size());
        CMapObj_Load(&root, nullptr);
        // One portal: a unit square in the plane x = 0, facing +x, between group 0 and group 1.
        const float verts[4][3] = {{0, -1, -1}, {0, 1, -1}, {0, 1, 1}, {0, -1, 1}};
        std::memcpy(root.m_portalVertexList, verts, sizeof verts);
        root.m_portalList[0].m_startVertex = 0;
        root.m_portalList[0].m_count = 4;
        root.m_portalList[0].m_plane.n = {1, 0, 0};
        root.m_portalList[0].m_plane.d = 0;
        root.m_portalRefList[0].m_portalIndex = 0;
        root.m_portalRefList[0].m_groupIndex = 1;
        root.m_portalRefList[0].m_side = 1;
        root.m_groupInfo[1].m_flags = 0x8;
        std::vector<C3Vector> points;
        for (int i = 0; i < 16; ++i)
            points.push_back({static_cast<float>(i) * 0.37f - 2.5f, static_cast<float>(i % 5) * 0.3f - 0.6f, 0.25f});
        Bytes ca = Fill(4 * points.size(), 17), cb = ca;
        SMOBatch batch{};
        batch.m_vertexEnd = static_cast<uint16_t>(points.size() - 1);
        for (CMapObjGroup* g : {&a, &b})
        {
            std::memset(g, 0, sizeof *g);
            g->m_transparencyBatchesCount = 1;
            g->m_batchList = &batch;
            g->m_vertexList = points.data();
            g->m_portalStart = 0;
            g->m_portalCount = 1;
        }
        a.m_colorVertexList = reinterpret_cast<CImVector*>(ca.data());
        b.m_colorVertexList = reinterpret_cast<CImVector*>(cb.data());
        reinterpret_cast<CMapObjGroup*(__fastcall*)(CMapObj*, void*, CMapObjGroup*)>(off::CMapObj::AttenTransVerts)(&root, nullptr, &a);
        CMapObj_AttenTransVerts(&root, nullptr, &b);
        // Wow.exe keeps the products in x87 precision before truncating to a byte; the baseline is built with SSE
        // floats, so a product a hair under an integer lands one lower.
        size_t differ = 0;
        int worst = 0;
        for (size_t i = 0; i < ca.size(); ++i)
            if (ca[i] != cb[i])
                ++differ, worst = std::max(worst, std::abs(ca[i] - cb[i]));
        std::printf("  AttenTransVerts: %zu of %zu colour bytes one apart (x87 against SSE precision)\n", differ, ca.size());
        Check(worst <= 1 && a.m_unkLoadedFlag == b.m_unkLoadedFlag,
              "CMapObj::AttenTransVerts: the same attenuated colours through a portal, to the last bit of precision");
    }

    /// Every stock root and its groups through Wow.exe's walk and the baseline's.
    void StockFolder(const char* folder)
    {
        std::map<std::string, Bytes> roots;
        std::map<std::string, std::vector<std::pair<std::string, Bytes>>> groups;
        auto lower = [](std::string s) { for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; };
        uint64_t empty = 0;
        wxl::corpus::Walk(folder, [](const std::string& p) { return p.size() > 4 && p.compare(p.size() - 4, 4, ".wmo") == 0; },
            [&](const wxl::corpus::File& f) {
                if (f.bytes.size() < 16)
                {
                    ++empty;
                    return;
                }
                const std::string path = lower(f.path);
                Bytes bytes(f.bytes.begin(), f.bytes.end());
                const uint32_t second = *reinterpret_cast<const uint32_t*>(bytes.data() + 12);
                if (second == Tag("MOHD"))
                    roots[path.substr(0, path.size() - 4)] = std::move(bytes);
                else if (second == Tag("MOGP") && path.size() > 8)
                    groups[path.substr(0, path.size() - 8)].emplace_back(path, std::move(bytes));
            });
        static CMapObj a, b;
        uint64_t rootsSame = 0, groupsRead = 0, groupsSame = 0, orphans = 0;
        std::string firstRoot, firstGroup;
        for (const auto& [name, file] : roots)
        {
            Bytes fa, fb;
            if (RootsAgree(file, a, b, fa, fb))
                ++rootsSame;
            else if (firstRoot.empty())
                firstRoot = name;
            auto it = groups.find(name);
            if (it == groups.end())
                continue;
            for (const auto& [path, bytes] : it->second)
            {
                ++groupsRead;
                if (GroupsAgree(bytes, &b))
                    ++groupsSame;
                else if (firstGroup.empty())
                    firstGroup = path;
            }
        }
        for (const auto& [name, list] : groups)
            orphans += roots.count(name) ? 0 : list.size();
        std::printf("stock folder: %zu roots, %llu groups read (%llu without a root), %llu empty files\n", roots.size(),
                    static_cast<unsigned long long>(groupsRead), static_cast<unsigned long long>(orphans),
                    static_cast<unsigned long long>(empty));
        if (!firstRoot.empty())
            std::printf("  first root that differs: %s\n", firstRoot.c_str());
        if (!firstGroup.empty())
            std::printf("  first group that differs: %s\n", firstGroup.c_str());
        Check(!roots.empty() && rootsSame == roots.size(), "every stock root: Load and CreateMaterials as Wow.exe's");
        Check(groupsRead > 0 && groupsSame == groupsRead, "every stock group: CreateDataPointers as Wow.exe's");
    }
}

int main(int argc, char** argv)
{
    const char* exe = stock::ExePath(argc, argv);
    if (!exe)
    {
        std::printf("no Wow.exe (argument or WXL_WOW_EXE): skipped\n");
        return stock::kSkipped;
    }
    std::string why;
    if (!stock::Map(exe, why))
    {
        Check(false, why.c_str());
        return test::Result();
    }
    stock::Stub(off::CMapObjGroup::GetLiquidType_7D7310, reinterpret_cast<const void*>(&StubGetLiquidType));
    stock::Stub(off::CMapObjGroup::FindLiquidType, reinterpret_cast<const void*>(&StubFindLiquidType));
    stock::Stub(off::CMapObjGroup::AllocVertArray, reinterpret_cast<const void*>(&StubAllocVertArray));
    stock::Stub(off::CMapObjGroup::GenLiquidVerts, reinterpret_cast<const void*>(&StubGenLiquidVerts));
    Roots();
    Groups();
    Colors();
    Attenuation();
    if (const char* folder = std::getenv("WXL_STOCK_WMO"); folder && *folder)
        StockFolder(folder);
    else
        std::printf("no stock map objects ($WXL_STOCK_WMO): the folder pass is skipped\n");
    return test::Result();
}
