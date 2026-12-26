// SPDX-License-Identifier: GPL-3.0-or-later
// The native map object functions beside Wow.exe's own: the client's files byte for byte (made up here, and every
// stock root and group of $WXL_STOCK_WMO), newer files by tag, and Wow.exe's own BSP ray query over what they fill.

#include "Check.hpp"
#include "PatchedImage.hpp"
#include "StockImage.hpp"
#include "WmoFixture.hpp"
#include "PolyQueries.hpp"
#include "BuildingRenderer.hpp"

#include "bind/Census.hpp"
#include "bind/Counts.hpp"
#include "bind/LevelBuild.hpp"
#include "bind/FileCheck.hpp"
#include "bind/GroupChunks.hpp"
#include "bind/Liquids.hpp"
#include "bind/Names.hpp"
#include "bind/QueryFaces.hpp"
#include "lod/Config.hpp"
#include "lod/Draw.hpp"
#include "lod/Levels.hpp"
#include "lod/Store.hpp"
#include "GroupHeap.hpp"
#include "LodEnvironment.hpp"
#include "bind/Batches.hpp"
#include "bind/Features.hpp"
#include "bind/RootSide.hpp"
#include "lod/LodSettings.hpp"
#include "native/ClientPatches.hpp"
#include "native/Natives.hpp"
#include "bind/Ambient.hpp"
#include "building/Buildings.hpp"
#include "draw/Config.hpp"
#include "draw/DiagnosticsSettings.hpp"
#include "draw/Programs.hpp"

#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CWorld.hpp"
#include "wxl/offsets/VBBList.hpp"
#include "wxl/offsets/free/A.hpp"
#include "wxl/offsets/AsyncFile.hpp"
#include "wxl/offsets/World.hpp"
#include "wxl/offsets/BspQuery.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CMapObjDef.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/CWorldScene.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/DayNight.hpp"
#include "NativeOffsets.hpp"
#include "wxl/offsets/free/H.hpp"
#include "wxl/offsets/free/S.hpp"
#include "wxl/offsets/free/T.hpp"

#include "wxl/corpus/Corpus.hpp"

#include <windows.h>

#include <cctype>
#include <cstdarg>
#include <initializer_list>
#include <utility>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <set>
#include <string>

namespace
{
    namespace stock = wxl::stock;
    namespace off = wxl::offsets;
    namespace native = wxl_modern_wmo::native;
    namespace bind = wxl_modern_wmo::bind;
    namespace patch = wxl_modern_wmo::patch;
    using namespace fixture;
    using test::Check;

    // The client's services a load reaches, stubbed alike for Wow.exe's functions and the natives.
    void __cdecl StubAllocVertArray(void* out, uint32_t) { *static_cast<void**>(out) = nullptr; }
    void __fastcall StubGenLiquidVerts(CMapObjGroup*, void*) {}
    void __fastcall StubHandleAntiportal(CMapObjGroup*, void*) {}
    void* __stdcall StubAlloc(size_t size, const char*, int32_t, uint32_t) { return std::calloc(size ? size : 1, 1); }
    uint32_t g_freed = 0;
    int32_t __stdcall StubFree(void* p, const char*, int32_t, uint32_t)
    {
        ++g_freed;
        std::free(p);
        return 1;
    }

    std::vector<std::string> g_textures;
    void* __cdecl StubLoadTexture(const char* name)
    {
        g_textures.emplace_back(name);
        return reinterpret_cast<void*>(static_cast<uintptr_t>(g_textures.size()));
    }

    std::set<std::string> g_files;
    std::string g_opened;
    std::string Lower(std::string s)
    {
        for (char& c : s)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    }
    int32_t __stdcall StubOpen(const char* name, void** file)
    {
        const bool there = g_files.count(Lower(name)) != 0;
        *file = there ? reinterpret_cast<void*>(1) : nullptr;
        return there;
    }
    int32_t __stdcall StubClose(void*) { return 1; }
    /// The reference the green placeholder's watch takes on the texture (draw/GreenWatch.cpp, HandleDuplicate 0x0047BF70):
    /// the stand-in handles of StubLoadTexture are no objects of the client's, so Wow.exe's own would write past them.
    uint32_t __cdecl StubDuplicate(uint32_t handle) { return handle; }
    /// The name as the client's ReadGroup opens it once its call is redirected: a newer group's GFID name for its own.
    int32_t __cdecl StubSafeOpen(const char* name, void** file)
    {
        g_opened = native::ReadGroupFileName(name);
        *file = reinterpret_cast<void*>(2);
        return 1;
    }
    uint32_t __stdcall StubFileSize(void*, uint32_t*) { return 64; }
    size_t __cdecl StubPrintf(char* out, size_t size, const char* format, ...)
    {
        va_list args;
        va_start(args, format);
        const int n = std::vsnprintf(out, size, format, args);
        va_end(args);
        return n < 0 ? 0 : static_cast<size_t>(n);
    }
    CAsyncObject g_async;
    CAsyncObject* __cdecl StubAsyncAlloc() { return &g_async; }
    void __cdecl StubAsyncRead(CAsyncObject*, int32_t) {}

    struct Placed
    {
        uint32_t ref;
        std::string name;
        CImVector color;
    };
    std::vector<Placed> g_placed;
    CMapDoodadDef g_doodads[8];
    CMapBaseObjLink g_links[8];
    CMapDoodadDef* __cdecl StubCreateDoodadDef(uint32_t ref, SMODoodadDef* def, char* name, uint32_t, C44Matrix*, uint16_t)
    {
        g_placed.push_back({ref, name, def->m_color});
        return &g_doodads[(g_placed.size() - 1) % 8];
    }
    CMapBaseObjLink* __cdecl StubAllocLink(void*)
    {
        CMapBaseObjLink* link = &g_links[g_placed.size() % 8];
        std::memset(link, 0, sizeof *link);
        return link;
    }

    const std::map<uint32_t, std::string>* g_lodNames = nullptr;
    const char* FakeNames(uint32_t id)
    {
        if (g_lodNames)
            if (const auto it = g_lodNames->find(id); it != g_lodNames->end())
                return it->second.c_str();
        static std::map<uint32_t, std::string> names = {
            {1001, "world\\a.blp"}, {1002, "world\\b.blp"}, {1003, "world\\c.blp"}, {1004, "world\\d.blp"},
            {1006, "world\\e.blp"}, {2001, "world\\doodad.m2"}, {2002, "world\\gone.m2"}, {2003, "world\\new.m3"},
            {3001, "world\\sky\\sky.m2"}, {5000, "world\\wmo\\x\\byid_000.wmo"}};
        const auto it = names.find(id);
        return it == names.end() ? nullptr : it->second.c_str();
    }
    bool AllLiquidsKnown(uint32_t) { return true; }

    /// A root's group list as the client's constructor leaves it: the groups' link offset, an empty terminator.
    void InitList(CMapObj& root)
    {
        auto& list = root.m_mapObjGroupList;
        list.m_linkoffset = offsetof(CMapObjGroup, m_asyncLoadLink);
        list.m_terminator.m_prevLink = &list.m_terminator;
        list.m_terminator.m_next = reinterpret_cast<CMapObjGroup*>(reinterpret_cast<uintptr_t>(&list.m_terminator) | 1);
    }

    /// Two objects equal, each pointer into one of its own buffers (or at its own root) compared by its place there.
    bool SameObjects(const void* a, const void* b, size_t size, std::initializer_list<std::pair<const Bytes*, const Bytes*>> buffers,
                     const void* rootA = nullptr, const void* rootB = nullptr)
    {
        const auto* pa = static_cast<const uint32_t*>(a);
        const auto* pb = static_cast<const uint32_t*>(b);
        for (size_t i = 0; i < size / 4; ++i)
        {
            if (pa[i] == pb[i])
                continue;   // the same value (a pointer to something shared, or a number that falls in a buffer)
            bool done = false;
            for (const auto& [ba, bb] : buffers)
            {
                const auto oa = reinterpret_cast<uintptr_t>(ba->data()), ob = reinterpret_cast<uintptr_t>(bb->data());
                if (pa[i] >= oa && pa[i] <= oa + ba->size())
                {
                    if (pb[i] - ob != pa[i] - oa)
                        return std::printf("  offset differs at 0x%zX: 0x%08X / 0x%08X\n", 4 * i, pa[i], pb[i]), false;
                    done = true;
                    break;
                }
            }
            if (!done && rootA && pa[i] == reinterpret_cast<uintptr_t>(rootA))
                done = pb[i] == reinterpret_cast<uintptr_t>(rootB) || (std::printf("  root pointer at 0x%zX\n", 4 * i), false);
            if (!done && pa[i] != pb[i])
                return std::printf("  differs at 0x%zX: 0x%08X / 0x%08X\n", 4 * i, pa[i], pb[i]), false;
            if (!done && rootA && pa[i] == reinterpret_cast<uintptr_t>(rootA))
                return false;
        }
        return true;
    }

    using Load = void(__fastcall*)(CMapObj*, void*);
    using Create = void(__fastcall*)(CMapObjGroup*, void*);
    using Pointers = void(__fastcall*)(CMapObjGroup*, void*, SIffChunk*);

    /// A root through Wow.exe's Load and CreateMaterials and through the natives: the same fields and bytes.
    bool RootsAgree(const Bytes& file, CMapObj& a, CMapObj& b, Bytes& fa, Bytes& fb)
    {
        fa = file, fb = file;
        std::memset(&a, 0, sizeof a);
        std::memset(&b, 0, sizeof b);
        a.m_pWmoData = fa.data(), b.m_pWmoData = fb.data();
        a.m_wmoFileSize = b.m_wmoFileSize = static_cast<int32_t>(file.size());
        reinterpret_cast<Load>(off::CMapObj::Load)(&a, nullptr);
        reinterpret_cast<Load>(off::CMapObj::CreateMaterials)(&a, nullptr);
        native::CMapObj_Load(&b, nullptr);
        native::CMapObj_CreateMaterials(&b, nullptr);
        return fa == fb && SameFields(&a, &b, sizeof a, fa, fb) && !bind::SideOf(&b);
    }

    /// A group's data pointers through Wow.exe and through the natives.
    bool PointersAgree(const Bytes& file, CMapObj* parent)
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
        reinterpret_cast<Pointers>(off::CMapObjGroup::CreateDataPointers)(&a, nullptr, reinterpret_cast<SIffChunk*>(fa.data() + 20 + 0x44));
        native::CMapObjGroup_CreateDataPointers(&b, nullptr, reinterpret_cast<SIffChunk*>(fb.data() + 20 + 0x44));
        return fa == fb && SameFields(&a, &b, sizeof a, fa, fb);
    }

    /// A whole group through Wow.exe's Create and the native one, each under its own copy of the root.
    bool CreatesAgree(const Bytes& group, const CMapObj& root, const Bytes& rootFile)
    {
        static CMapObj ra, rb;
        Bytes fra = rootFile, frb = rootFile, fa = group, fb = group;
        std::memcpy(&ra, &root, sizeof ra);
        std::memcpy(&rb, &root, sizeof rb);
        const auto shift = [](CMapObj& r, const Bytes& from, Bytes& to) {
            auto* raw = reinterpret_cast<uint32_t*>(&r);
            const auto base = reinterpret_cast<uintptr_t>(from.data());
            for (size_t i = 0; i < sizeof r / 4; ++i)
                if (raw[i] >= base && raw[i] <= base + from.size())
                    raw[i] = static_cast<uint32_t>(raw[i] - base + reinterpret_cast<uintptr_t>(to.data()));
        };
        shift(ra, rootFile, fra), shift(rb, rootFile, frb);
        InitList(ra), InitList(rb);
        static CMapObjGroup a, b;
        std::memset(&a, 0, sizeof a);
        std::memset(&b, 0, sizeof b);
        a.m_parent = &ra, b.m_parent = &rb;
        a.m_filePtr = fa.data(), b.m_filePtr = fb.data();
        a.m_fileSize = b.m_fileSize = static_cast<int32_t>(group.size());
        g_textures.clear();
        reinterpret_cast<Create>(off::CMapObjGroup::Create)(&a, nullptr);
        const std::vector<std::string> stockTextures = g_textures;
        g_textures.clear();
        native::CMapObjGroup_Create(&b, nullptr);
        a.m_asyncLoadLink = {}, b.m_asyncLoadLink = {};
        ra.m_mapObjGroupList = {}, rb.m_mapObjGroupList = {};
        static int told = 0;
        const bool files = fa == fb, roots = fra == frb, textures = stockTextures == g_textures;
        const bool same = files && roots && textures && SameObjects(&a, &b, sizeof a, {{&fa, &fb}, {&fra, &frb}}, &ra, &rb) &&
                          SameObjects(&ra, &rb, sizeof ra, {{&fra, &frb}, {&fa, &fb}});
        if (!same && told++ < 5)
            std::printf("  Create differs: group file %d, root file %d, textures %d (%zu / %zu)\n", files, roots, textures,
                        stockTextures.size(), g_textures.size());
        return same;
    }

#include "CleanroomRootTest.inl"

    void ClientFiles()
    {
        static CMapObj a, b;
        Bytes fa, fb;
        bool same = true;
        for (bool sky : {true, false})
            for (bool nan : {true, false})
                for (bool mcvp : {true, false})
                    same = same && RootsAgree(MakeRoot(sky, nan, mcvp, 2), a, b, fa, fb);
        Check(same, "CMapObj::Load and CreateMaterials by tag: Wow.exe's fields and bytes for every client root made up");
        CleanroomLoad();
        static CMapObj parent;
        static SMOHeader header;
        parent.m_header = &header;
        same = true;
        for (uint32_t rootFlags : {0u, 8u})
            for (uint32_t flags : {0x0u, 0x200u | 0x800u, 0x1u, 0x4u, 0x1000u, 0x2000000u | 0x1000000u | 0x4u, 0x1000000u,
                                   0x1u | 0x4u | 0x200u | 0x800u | 0x1000u | 0x2000000u | 0x1000000u})
            {
                header.m_flags = static_cast<uint16_t>(rootFlags);
                same = same && PointersAgree(MakeGroup(flags, 6), &parent);
            }
        Check(same, "CMapObjGroup::CreateDataPointers by tag: Wow.exe's fields for every mix of optional chunks");
        Bytes rootFile = MakeRoot(true, false, false, 2);
        static CMapObj root;
        Bytes keep = rootFile;
        std::memset(&root, 0, sizeof root);
        root.m_pWmoData = keep.data();
        root.m_wmoFileSize = static_cast<int32_t>(keep.size());
        native::CMapObj_Load(&root, nullptr);
        native::CMapObj_CreateMaterials(&root, nullptr);
        Check(CreatesAgree(MakeBox(Layout::Client), root, keep) && CreatesAgree(MakeGroup(0x1 | 0x4, 6), root, keep),
              "CMapObjGroup::Create: Wow.exe's group, root materials and textures for client groups");
    }

    /// Wow.exe's own BSP ray query (CMapObj::Intersect, through the leaf triangle cache that crashed on the 1.2
    /// module's groups), guarded: false when it faults.
    bool Intersect(CMapObj* root, uint32_t group, C3Vector start, C3Vector end, bool& hit, float& t, int32_t& face)
    {
        using Fn = bool(__fastcall*)(CMapObj*, void*, C3Vector&, C3Vector&, float*, uint32_t, uint32_t, uint32_t, int32_t*);
        t = 1.0f, face = -1;
        WXL_SEH_TRY(wxl::seh::Catch::Any)
        {
            hit = reinterpret_cast<Fn>(off::CMapObj::Intersect)(root, nullptr, start, end, &t, 0, 0, group, &face);
        }
        WXL_SEH_EXCEPT
        {
            return false;
        }
        return true;
    }

    /// Rays through a box group in every axis: each hits a face of the box, nothing faults.
    bool RaysHit(CMapObj* root, uint32_t group, std::vector<std::tuple<bool, float, int32_t>>* out = nullptr)
    {
        bool all = true;
        const C3Vector dirs[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
        for (const C3Vector& d : dirs)
            for (float o : {-0.5f, 0.0f, 0.75f})
            {
                const C3Vector start{d.x * 10 + (d.x == 0 ? o : 0), d.y * 10 + (d.y == 0 ? o : 0), d.z * 10 + (d.z == 0 ? o : 0)};
                const C3Vector end{-start.x, -start.y, -start.z};
                bool hit = false;
                float t;
                int32_t face;
                if (!Intersect(root, group, start, end, hit, t, face))
                    return false;
                all = all && hit && face >= 0 && face < 12;
                if (out)
                    out->emplace_back(hit, t, face);
            }
        return all;
    }

#include "NativeNewerFiles.inl"
#include "NativeCensus.inl"
#include "NativeQueries.inl"
#include "CleanroomQueriesTest.inl"
#include "CleanroomSegmentTest.inl"
#include "CleanroomDigestTest.inl"
#include "CleanroomLightingTest.inl"
#include "CleanroomVolumeTest.inl"
#include "CleanroomGroupTest.inl"
#include "CleanroomRefsTest.inl"
#include "NativeLevels.inl"
#include "NativeLodBases.inl"
#include "NativeLodDraw.inl"
#include "NativeLodTold.inl"
#include "NativeStockFolder.inl"
#include "CleanroomPrepareTest.inl"
#include "CleanroomHorizonTest.inl"
}

int main(int argc, char** argv)
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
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
    lodenv::Install();
    stock::Stub(off::CMapObjGroup::AllocVertArray, reinterpret_cast<const void*>(&StubAllocVertArray));
    stock::Stub(off::CMapObjGroup::GenLiquidVerts, reinterpret_cast<const void*>(&StubGenLiquidVerts));
    stock::Stub(off::CMapObjGroup::HandleAntiportal, reinterpret_cast<const void*>(&StubHandleAntiportal));
    stock::Stub(off::CMap::LoadTexture, reinterpret_cast<const void*>(&StubLoadTexture));
    stock::Stub(off::SMemAlloc, reinterpret_cast<const void*>(&StubAlloc));
    stock::Stub(off::SMemFree, reinterpret_cast<const void*>(&StubFree));
    stock::Stub(off::SFileOpenFile, reinterpret_cast<const void*>(&StubOpen));
    stock::Stub(off::SFileCloseFile, reinterpret_cast<const void*>(&StubClose));
    stock::Stub(off::HandleDuplicate, reinterpret_cast<const void*>(&StubDuplicate));
    stock::Stub(off::CMap::SafeOpen, reinterpret_cast<const void*>(&StubSafeOpen));
    stock::Stub(off::SFileGetFileSize, reinterpret_cast<const void*>(&StubFileSize));
    stock::Stub(off::AsyncFileReadAllocObject, reinterpret_cast<const void*>(&StubAsyncAlloc));
    stock::Stub(off::AsyncFileReadObject, reinterpret_cast<const void*>(&StubAsyncRead));
    stock::Stub(off::SStrPrintf, reinterpret_cast<const void*>(&StubPrintf));
    stock::Stub(off::CMap::CreateDoodadDef_7BEF40, reinterpret_cast<const void*>(&StubCreateDoodadDef));
    stock::Stub(off::CMap::AllocBaseObjLink, reinterpret_cast<const void*>(&StubAllocLink));
    // The client's list of groups in flight, as its static constructor leaves it.
    auto& loading = *reinterpret_cast<TSList_CMapObjGroup_TSGetExplicitLink_CMapObjGroup*>(off::CMapObj::s_loadedGroups);
    loading.m_linkoffset = offsetof(CMapObjGroup, m_asyncLoadLink);
    loading.m_terminator.m_prevLink = &loading.m_terminator;
    loading.m_terminator.m_next = reinterpret_cast<CMapObjGroup*>(reinterpret_cast<uintptr_t>(&loading.m_terminator) | 1);
    MapCensus();
    ClientFiles();
    CleanroomGroupCreate();
    NewerFiles();
    RaysAgree();
    polyq::RecordBoxQueries();
    WidePolys();
    LargeLeaf();
    CleanroomQueryEnd();
    CleanroomGroundType();
    CleanroomSegmentLink();
    CleanroomSegment();
    CleanroomLinkFaces();
    CleanroomDigest();
    CleanroomLighting();
    CleanroomVolumeBox();
    CleanroomVolumeFrustum();
    CleanroomMaterial();
    CleanroomRefs();
    LodLevels();
    LodLifetime();
    LodDraw();
    LodRefused();
    LodTold();
    CleanroomPrepare();
    CleanroomHorizon();
    if (const char* folder = std::getenv("WXL_STOCK_WMO"); folder && *folder)
        StockFolder(folder);
    else
        std::printf("no stock map objects ($WXL_STOCK_WMO): the folder pass is skipped\n");
    return test::Result();
}
