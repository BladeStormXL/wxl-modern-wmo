// SPDX-License-Identifier: GPL-3.0-or-later
// Every root of a corpus and its groups through the native load, as the client reads them (ReadGroup's preload
// path): every slot inside its file, the bytes kept held to the budget, and Wow.exe's own BSP ray query over every
// group made, none faulting. WXL_CORPUS_DIR (folders separated by ';'), WXL_LISTFILE for names by FileDataID,
// WXL_CORPUS_FILES for the folders whose files the client would also see (textures, models).

#include "Check.hpp"
#include "StockImage.hpp"
#include "PolyQueries.hpp"

#include "bind/Batches.hpp"
#include "bind/Census.hpp"
#include "bind/Counts.hpp"
#include "bind/Features.hpp"
#include "bind/FileCheck.hpp"
#include "bind/GroupChunks.hpp"
#include "bind/Liquids.hpp"
#include "bind/Names.hpp"
#include "bind/RootSide.hpp"
#include "limits/Shaders.hpp"
#include "lod/Levels.hpp"
#include "lod/Store.hpp"
#include "GroupHeap.hpp"
#include "LodEnvironment.hpp"
#include "lod/Select.hpp"
#include "native/Natives.hpp"

#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/WowClientDB.hpp"
#include "wxl/offsets/free/H.hpp"
#include "wxl/offsets/free/S.hpp"
#include "wxl/formats/FileDataIds.hpp"
#include "wxl/formats/WmoFormat.hpp"

#include "wxl/corpus/Corpus.hpp"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace
{
    namespace stock = wxl::stock;
    namespace off = wxl::offsets;
    namespace native = wxl_modern_wmo::native;
    namespace bind = wxl_modern_wmo::bind;
    namespace limits = wxl_modern_wmo::limits;
    namespace lod = wxl_modern_wmo::lod;
    using namespace wxl_modern_wmo::client;
    using test::Check;

    using Bytes = std::vector<uint8_t>;

    std::string Canonical(std::string s)
    {
        for (char& c : s)
            c = c == '/' ? '\\' : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    }

    // The client's file layer over one corpus folder: names as the archives compare them.
    std::string g_root;
    std::set<std::string> g_files;
    std::map<std::string, std::string> g_paths;   // canonical name -> path in the folder
    std::string g_opened;

    int32_t __stdcall StubOpen(const char* name, void** file)
    {
        const bool there = g_files.count(Canonical(name)) != 0;
        *file = there ? reinterpret_cast<void*>(1) : nullptr;
        return there;
    }
    int32_t __stdcall StubClose(void*) { return 1; }
    /// The name as the client's ReadGroup opens it once its call is redirected: a newer group's GFID name for its own.
    int32_t __cdecl StubSafeOpen(const char* name, void** file)
    {
        g_opened = Canonical(native::ReadGroupFileName(name));
        *file = reinterpret_cast<void*>(2);
        return 1;
    }
    Bytes g_group;
    uint32_t __stdcall StubFileSize(void*, uint32_t*)
    {
        g_group.clear();
        const auto it = g_paths.find(g_opened);
        if (it != g_paths.end())
        {
            std::ifstream in(g_root + "/" + it->second, std::ios::binary);
            g_group.assign(std::istreambuf_iterator<char>(in), {});
        }
        return static_cast<uint32_t>(g_group.size());
    }
    int32_t __cdecl StubSafeRead(const char*, void*, void* buffer, uint32_t size)
    {
        std::memcpy(buffer, g_group.data(), size < g_group.size() ? size : g_group.size());
        return 1;
    }
    void* __stdcall StubAlloc(size_t size, const char*, int32_t, uint32_t) { return std::calloc(size ? size : 1, 1); }
    int32_t __stdcall StubFree(void* p, const char*, int32_t, uint32_t)
    {
        std::free(p);
        return 1;
    }
    uint32_t g_textures = 0;
    void* __cdecl StubLoadTexture(const char*) { return reinterpret_cast<void*>(static_cast<uintptr_t>(++g_textures)); }
    uint32_t __cdecl StubHandleDuplicate(uint32_t handle) { return handle; }
    void __cdecl StubHandleClose(void*) {}
    void __cdecl StubAllocVertArray(void* out, uint32_t) { *static_cast<void**>(out) = nullptr; }
    void __fastcall StubGenLiquidVerts(CMapObjGroup*, void*) {}
    void __fastcall StubHandleAntiportal(CMapObjGroup*, void*) {}
    bool AllLiquidsKnown(uint32_t) { return true; }
    CMapDoodadDef g_doodad;
    CMapBaseObjLink g_link;
    CMapDoodadDef* __cdecl StubCreateDoodadDef(uint32_t, SMODoodadDef*, char*, uint32_t, C44Matrix*, uint16_t) { return &g_doodad; }
    CMapBaseObjLink* __cdecl StubAllocLink(void*)
    {
        std::memset(&g_link, 0, sizeof g_link);
        return &g_link;
    }
    size_t __cdecl StubPrintf(char* out, size_t size, const char* format, ...)
    {
        va_list args;
        va_start(args, format);
        const int n = std::vsnprintf(out, size, format, args);
        va_end(args);
        return n < 0 ? 0 : static_cast<size_t>(n);
    }

    wxl::formats::FdidIndex g_index;
    const char* IndexName(uint32_t id) { return g_index.Name(id); }

#include "RetailQueries.inl"
#include "RetailTallies.inl"
#include "RetailRoots.inl"
}

int main(int argc, char** argv)
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const char* exe = stock::ExePath(argc, argv);
    const char* corpus = std::getenv("WXL_CORPUS_DIR");
    if (!exe || !corpus || !*corpus)
    {
        std::printf("no Wow.exe or no corpus (WXL_WOW_EXE, WXL_CORPUS_DIR): skipped\n");
        return stock::kSkipped;
    }
    std::string why;
    if (!stock::Map(exe, why))
    {
        Check(false, why.c_str());
        return test::Result();
    }
    stock::Stub(off::SFileOpenFile, reinterpret_cast<const void*>(&StubOpen));
    stock::Stub(off::SStrPrintf, reinterpret_cast<const void*>(&StubPrintf));
    stock::Stub(off::SFileCloseFile, reinterpret_cast<const void*>(&StubClose));
    stock::Stub(off::CMap::SafeOpen, reinterpret_cast<const void*>(&StubSafeOpen));
    stock::Stub(off::CMap::SafeRead, reinterpret_cast<const void*>(&StubSafeRead));
    stock::Stub(off::SFileGetFileSize, reinterpret_cast<const void*>(&StubFileSize));
    stock::Stub(off::SMemAlloc, reinterpret_cast<const void*>(&StubAlloc));
    stock::Stub(off::SMemFree, reinterpret_cast<const void*>(&StubFree));
    stock::Stub(off::CMap::LoadTexture, reinterpret_cast<const void*>(&StubLoadTexture));
    stock::Stub(off::HandleClose, reinterpret_cast<const void*>(&StubHandleClose));
    // The reference taken on the placeholder of a texture the archives lack: the stand-in textures are no objects of the client's.
    stock::Stub(off::HandleDuplicate, reinterpret_cast<const void*>(&StubHandleDuplicate));
    stock::Stub(off::CMapObjGroup::AllocVertArray, reinterpret_cast<const void*>(&StubAllocVertArray));
    stock::Stub(off::CMapObjGroup::GenLiquidVerts, reinterpret_cast<const void*>(&StubGenLiquidVerts));
    stock::Stub(off::CMapObjGroup::HandleAntiportal, reinterpret_cast<const void*>(&StubHandleAntiportal));
    // The client's ReadGroup makes a preloaded group through CMapObjGroup::Create: the native one, as the installer's hook
    // has it.
    stock::Stub(off::CMapObjGroup::Create, reinterpret_cast<const void*>(&native::CMapObjGroup_Create));
    lodenv::Install();
    bind::SetLiquidCheck(&AllLiquidsKnown);
    groupheap::Install();
    // The client's shaders on: a material's second texture is loaded with it.
    *reinterpret_cast<int32_t*>(::wxl::offsets::CShaderEffect::s_enableShaders) = 1;
    // Wow.exe's face readers replaced by the natives (as the installer does), box queries recorded.
    polyq::UseNatives(true);
    polyq::RecordBoxQueries();
    stock::Stub(::wxl::offsets::WowClientDB_LiquidTypeRec::GetRecord, reinterpret_cast<const void*>(&StubLiquidTypeRecord));
    stock::Stub(off::CMap::CreateDoodadDef_7BEF40, reinterpret_cast<const void*>(&StubCreateDoodadDef));
    stock::Stub(off::CMap::AllocBaseObjLink, reinterpret_cast<const void*>(&StubAllocLink));
    Bytes indexBytes;
    if (const char* listfile = std::getenv("WXL_LISTFILE"); listfile && *listfile)
    {
        std::ifstream in(listfile, std::ios::binary);
        const std::string csv((std::istreambuf_iterator<char>(in)), {});
        indexBytes = wxl::formats::BuildFdidIndex(csv, 0);
        if (g_index.Open(indexBytes))
            bind::SetNameSource(&IndexName);
        std::printf("listfile: %zu names\n", g_index.Count());
    }
    Totals t;
    const std::string list = corpus;
    for (size_t at = 0; at <= list.size();)
    {
        const size_t end = std::min(list.find(';', at), list.size());
        g_root = list.substr(at, end - at);
        at = end + 1;
        if (g_root.empty())
            continue;
        g_files.clear();
        g_paths.clear();
        bind::ForgetFiles();
        // The other folders the client's file layer would see beside this one (textures, models): names only.
        if (const char* others = std::getenv("WXL_CORPUS_FILES"); others && *others)
        {
            const std::string more = others;
            for (size_t from = 0; from <= more.size();)
            {
                const size_t stop = std::min(more.find(';', from), more.size());
                const std::string folder = more.substr(from, stop - from);
                from = stop + 1;
                if (!folder.empty())
                    wxl::corpus::Walk(folder, [](const std::string& path) { g_files.insert(Canonical(path)); return false; },
                                      [](const wxl::corpus::File&) {});
            }
        }
        // Every file's name first, as the archives would answer for it; then each root read and loaded.
        wxl::corpus::Walk(g_root, [](const std::string& path) {
            const std::string name = Canonical(path);
            g_files.insert(name);
            g_paths[name] = path;
            return false;
        }, [](const wxl::corpus::File&) {});
        wxl::corpus::Walk(g_root, [](const std::string& path) {
            wxl::formats::wmo::FileKind kind;
            const size_t slash = path.find_last_of('/');
            return wxl::formats::wmo::KindOf(path.substr(slash == std::string::npos ? 0 : slash + 1), kind) &&
                   kind == wxl::formats::wmo::FileKind::Root;
        }, [&](const wxl::corpus::File& f) {
            if (f.bytes.size() < 16 || *reinterpret_cast<const uint32_t*>(f.bytes.data() + 12) != wxl::formats::Tag("MOHD"))
                return;
            Bytes file(f.bytes.begin(), f.bytes.end());
            ReadRoot(f.path, file, t);
        });
        std::printf("%s: %llu roots so far\n", g_root.c_str(), static_cast<unsigned long long>(t.roots));
        static LodTally before;
        static uint32_t info2Before = 0;
        PrintLevels(g_root.c_str(), Since(g_lod, before), bind::GetCounts().lodGroupInfo2 - info2Before);
        before = g_lod, info2Before = bind::GetCounts().lodGroupInfo2;
        static lod::Counters made;
        const lod::Counters now = lod::Now();
        std::printf("  level groups made %u, not drawable %u (MOVX %u, portal range %u, files %u, other %u), refused by the cap %u, "
                    "left alive %u, peak resident %.1f MB\n",
                    now.made - made.made, now.notDrawable - made.notDrawable, now.movx - made.movx, now.portals - made.portals,
                    now.files - made.files, now.other - made.other, now.budget - made.budget, now.live,
                    static_cast<double>(now.peakBytes) / 1048576.0);
        made = now;
    }
    const bind::Counts& c = bind::GetCounts();
    std::printf("\n%llu roots (%u newer), %llu groups asked, %llu made (%u newer)\n", static_cast<unsigned long long>(t.roots),
                c.roots, static_cast<unsigned long long>(t.groupsAsked), static_cast<unsigned long long>(t.groupsMade), c.groups);
    std::printf("left out: groups with MPY2 polys %u, MOVX indices %u, no BSP %u, cut %u, absent %u\n", c.widePolys,
                c.wideIndices, c.noBsp, c.cutGroups, c.absentGroups);
    std::printf("MPY2 groups %llu: face rays %llu, missed %llu (first %s), in leaves past the client's 8,192 faces a query tests %llu (rayed too with LargeLeaves); box queries %llu, mismatched %llu, past the pools' faces %llu; ground types %llu (MOQG %llu), mismatched %llu\n",
                static_cast<unsigned long long>(g_wide.groups), static_cast<unsigned long long>(g_wide.faceRays),
                static_cast<unsigned long long>(g_wide.faceMisses), g_wide.firstMiss.empty() ? "-" : g_wide.firstMiss.c_str(),
                static_cast<unsigned long long>(g_wide.faceRaysCapped),
                static_cast<unsigned long long>(g_wide.boxGroups), static_cast<unsigned long long>(g_wide.boxMismatch),
                static_cast<unsigned long long>(g_wide.boxOverflow), static_cast<unsigned long long>(g_wide.groundTypes),
                static_cast<unsigned long long>(g_wide.queryGround), static_cast<unsigned long long>(g_wide.groundMismatch));
        std::printf("liquids %llu (newer kept %u, no material %u, untyped %u): type mismatches %llu%s%s; tiles %llu, drawn %llu, without liquid %llu; strip triangles on an undrawn tile %llu, drawn tiles the strip misses %llu; queries %llu, mismatched %llu; drawn heights past the group's box by 1 yd %llu, by 10 yd %llu\n",
                static_cast<unsigned long long>(g_liquid.groups), c.liquidsKept, c.liquidsNoMaterial, c.liquidsLeftOut,
                static_cast<unsigned long long>(g_liquid.typeMismatch), g_liquid.firstMismatch.empty() ? "" : ", first in ",
                g_liquid.firstMismatch.c_str(), static_cast<unsigned long long>(g_liquid.tiles),
                static_cast<unsigned long long>(g_liquid.drawnTiles), static_cast<unsigned long long>(g_liquid.undrawnTiles),
                static_cast<unsigned long long>(g_liquid.strayTriangles), static_cast<unsigned long long>(g_liquid.missingTiles),
                static_cast<unsigned long long>(g_liquid.queries), static_cast<unsigned long long>(g_liquid.queryMismatch),
                static_cast<unsigned long long>(g_liquid.heightsOutside), static_cast<unsigned long long>(g_liquid.heightsFar));
        std::printf("groups kept loaded and empty %llu, left unloaded %llu\n", static_cast<unsigned long long>(t.groupsKeptEmpty),
                static_cast<unsigned long long>(t.groupsUnloaded));
    std::printf("batches by their wide material id %u (naming a material past their root's %u), liquids untyped %u, flags cleared %u\n",
                c.wideBatches, c.batchesPastMaterials, c.liquidsLeftOut, c.flagsCleared);
    std::printf("doodads of newer roots: placed %u, skipped: id zero or past MODI %u, absent %u, M3 %u (groups left out %u)\n",
                c.doodadsPlaced, c.doodadsUnnamed, c.doodadsAbsent, c.doodadsNoReader, c.doodadsLeftOut);
    std::printf("materials of a newer shader on their stock family %u, unnamed ids %u, textures absent %u, textures loaded %u\n",
                c.shadersMapped, c.unnamed, c.absentTextures, g_textures);
    // Every newer shader id the corpus holds, with the client's stock family it is drawn by.
    {
        uint64_t batches = 0;
        for (uint32_t shader = limits::kStockShaders; shader < limits::kShaderIds; ++shader)
        {
            const ShaderTally& s = g_shaders[shader];
            if (!s.materials)
                continue;
            batches += s.batches;
            std::printf("shader %u: %llu materials, %llu batches in %llu groups: stock family %u (classic path) or %u (unified path)\n",
                        shader, static_cast<unsigned long long>(s.materials), static_cast<unsigned long long>(s.batches),
                        static_cast<unsigned long long>(s.groups), limits::StockFamily(shader, false), limits::StockFamily(shader, true));
        }
        std::printf("newer shader batches drawn by their stock family: %llu\n", static_cast<unsigned long long>(batches));
    }
    // What the log would say of a map made of them all, one building at a time in memory.
    for (const std::string& line : bind::census::Lines(0, true))
        std::printf("%s\n", line.c_str());
    // Every root with MOHD 0x10: its levels from GFID, each level file present, or why not.
    {
        const uint64_t present = PrintLevels("all folders", g_lod, c.lodGroupInfo2);
        Check(g_lod.withLevels + g_lod.flaggedSingle + g_lod.noLevels == g_lod.flagged && c.lodRoots == g_lod.withLevels &&
                  g_lod.noLevels == 0,
              "every root with MOHD 0x10 and numLod past 1 has its levels from GFID (whole levels; a shorter GFID listed)");
        Check(present > 0 || g_lod.withLevels == 0, "level files resolved: present, or no file, or a reason listed above");
        const lod::Counters made = lod::Now();
        Check(made.made + made.notDrawable + made.budget == present && made.live == 0,
              "every present level file made into its level group or not drawable with its reason, every one freed with its root");
    }
    std::printf("Wow.exe's BSP ray query: %llu rays, %llu hits, %llu faults%s%s\n", static_cast<unsigned long long>(t.rays),
                static_cast<unsigned long long>(t.hits), static_cast<unsigned long long>(t.faults),
                t.firstFault.empty() ? "" : ", first in ", t.firstFault.c_str());
    t.budget.Print(stdout);
    Check(t.roots > 0, "the corpus has roots");
    Check(t.outOfBounds == 0, t.outOfBounds ? ("every slot inside its file (first out: " + t.firstOut + ")").c_str()
                                            : "every root and group slot inside its file");
    Check(t.faults == 0, "Wow.exe's BSP ray query over every group made: no fault; over every group kept empty: no fault, no hit");
    Check(c.widePolys == 0 && g_wide.groups == c.widePolyGroups,
          "every group with MPY2 faces made (none left out), its faces read at 4 bytes");
    Check(g_wide.faceMisses == 0,
          "a ray through the middle of each sampled BSP face of every MPY2 group finds it or a nearer face, on that face's plane");
    Check(g_wide.boxMismatch == 0, "a box around every MPY2 group finds every face of its BSP");
    Check(g_wide.groundMismatch == 0, "GetGroundType over every MPY2 face: MOQG's value where it carries one, else its material's");
    Check(g_liquid.groups > 0 && g_liquid.typeMismatch == 0, "every liquid typed as its MOGP and its root's MOHD say");
    Check(g_liquid.strayTriangles == 0 && g_liquid.missingTiles == 0,
          "Wow.exe's liquid strip draws every tile with liquid and never a tile without (0x?F) or a shared one (0x80)");
    Check(g_liquid.queryMismatch == 0,
          "Wow.exe's QueryLiquid at every tile: the group's type at the file's height over liquid, nothing over a tile without");
    Check(t.groupsUnloaded == 0, "every group the client asks for ends loaded (made, or left out and kept empty): no loading barrier");
    Check(c.batchesPastMaterials == 0, "every batch names a material its root has (by its wide id where it keeps one)");
    Check(t.budget.Over(stdout) == 0, "every root and its groups within the budget: files + the root's side");
    return test::Result();
}
