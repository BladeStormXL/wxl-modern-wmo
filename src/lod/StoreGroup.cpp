// SPDX-License-Identifier: GPL-3.0-or-later
// The level group object: its file opened and read, made into a group, freed, and its textures checked.

#include "lod/StoreState.hpp"

#include "bind/Batches.hpp"
#include "bind/Counts.hpp"
#include "bind/EmptyGroup.hpp"
#include "bind/FileCheck.hpp"
#include "bind/LevelBuild.hpp"
#include "bind/Names.hpp"
#include "bind/RootSide.hpp"
#include "lod/Config.hpp"
#include "lod/Environment.hpp"
#include "lod/Levels.hpp"
#include "lod/LodSettings.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/free/A.hpp"
#include "wxl/offsets/free/S.hpp"
#include "wxl/offsets/free/T.hpp"

#include <windows.h>

#include <algorithm>
#include <cstring>
#include <map>
#include <vector>

namespace wxl_modern_wmo::lod::store
{
    using namespace wxl_modern_wmo::client;

    namespace
    {
        namespace off = ::wxl::offsets;
        namespace stock
        {
            inline const auto CMap_SafeOpen = reinterpret_cast<int32_t(__cdecl*)(const char*, SFileImpl**)>(off::CMap::SafeOpen);
            inline const auto CMap_SafeRead = reinterpret_cast<int32_t(__cdecl*)(const char*, SFileImpl*, void*, uint32_t)>(off::CMap::SafeRead);
            inline const auto SFileGetFileSize = reinterpret_cast<uint32_t(__stdcall*)(SFileImpl*, uint32_t*)>(off::SFileGetFileSize);
            inline const auto SFileCloseFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl*)>(off::SFileCloseFile);
            inline const auto SMemFree = reinterpret_cast<int32_t(__stdcall*)(void*, const char*, int32_t, uint32_t)>(off::SMemFree);
            inline const auto SMemAlloc = reinterpret_cast<void*(__stdcall*)(size_t, const char*, int32_t, uint32_t)>(off::SMemAlloc);
            inline const auto AsyncFileReadAllocObject = reinterpret_cast<CAsyncObject*(__cdecl*)()>(off::AsyncFileReadAllocObject);
            inline const auto AsyncFileReadObject = reinterpret_cast<void(__cdecl*)(CAsyncObject*, int32_t)>(off::AsyncFileReadObject);
            inline const auto AsyncFileReadDestroyObject = reinterpret_cast<off::AsyncFileReadDestroyObjectFn>(off::AsyncFileReadDestroyObject);
            inline const auto AllocMapObjGroup = reinterpret_cast<CMapObjGroup*(__cdecl*)()>(off::CMap::AllocMapObjGroup);
            inline const auto FreeMapObjGroup = reinterpret_cast<off::CMap::FreeMapObjGroupFn>(off::CMap::FreeMapObjGroup);
            inline const auto FreeVB = reinterpret_cast<uint32_t(__fastcall*)(CMapObjGroup*, void*)>(off::CMapObjGroup::FreeVB);
            inline const auto TextureGetGxTex = reinterpret_cast<CGxTex*(__cdecl*)(CTexture*, int32_t, CStatus*)>(off::TextureGetGxTex);
        }

        /// A level file's open timed by the environment (the pass trace), when it times them.
        struct OpenTimer
        {
            Environment* environment = GetEnvironment();
            uint64_t begun = environment ? environment->OpenBegin() : 0;
            OpenTimer() = default;
            ~OpenTimer()
            {
                if (environment)
                    environment->OpenEnd(begun);
            }
            OpenTimer(const OpenTimer&) = delete;
            OpenTimer& operator=(const OpenTimer&) = delete;
        };

        double NowMs()
        {
            static LARGE_INTEGER frequency{};
            if (!frequency.QuadPart)
                QueryPerformanceFrequency(&frequency);
            LARGE_INTEGER now;
            QueryPerformanceCounter(&now);
            return frequency.QuadPart ? static_cast<double>(now.QuadPart) * 1000.0 / static_cast<double>(frequency.QuadPart) : 0.0;
        }

        void Account(Level& l, int64_t bytes)
        {
            g_counters.residentBytes = static_cast<uint64_t>(static_cast<int64_t>(g_counters.residentBytes) + bytes);
            if (g_counters.residentBytes > g_counters.peakBytes)
                g_counters.peakBytes = g_counters.residentBytes;
            l.bytes = bytes > 0 ? static_cast<uint32_t>(bytes) : 0;
        }

        void NotDrawable(Level& l, const CMapObj* root, uint32_t index, uint32_t level, const char* why)
        {
            l.state = LevelState::kNotDrawable;
            l.why = why;
            ++g_counters.notDrawable;
            if (std::strstr(why, "MOVX"))
                ++g_counters.movx;
            else if (std::strstr(why, "portal"))
                ++g_counters.portals;
            else if (std::strstr(why, "file") || std::strstr(why, "archives") || std::strstr(why, "names"))
                ++g_counters.files;
            else
                ++g_counters.other;
            if (bind::LogFew(g_toldNotDrawable))
                wxl::Log::Info("map object LOD: {} group {} level {} not drawable ({}): base kept", root->m_wmoName, index, level, why);
        }

        /// A level group's file has no MOCV (the baked texture of its material carries the lighting), where the client's
        /// vertex buffer fill gives a group without colours black under the unified path (the root's flag 0x2): the
        /// batches then draw black. The group takes the client's own neutral colour (0x7F7F7F, opaque: its default of the
        /// classic path), as a MOCV of that value read from the file would give.
        void GiveNeutralColors(Level& l)
        {
            CMapObjGroup* group = l.group;
            const int32_t count = group->m_vertexListCount;
            if (group->m_colorVertexList || count <= 0)
                return;
            auto* colors = static_cast<CImVector*>(stock::SMemAlloc(sizeof(CImVector) * static_cast<size_t>(count), "MapObjRead.cpp", 0, 0));
            if (!colors)
                return;
            for (int32_t i = 0; i < count; ++i)
                colors[i].b = colors[i].g = colors[i].r = 0x7F, colors[i].a = 0xFF;
            group->m_colorVertexList = colors;
            group->m_colorVertexListSize = count;
            l.colors = colors;
        }

        /// The read file made into the level group (render-only Create), or the reason it cannot be drawn.
        void Build(Level& l, const CMapObj* root, uint32_t index, uint32_t level)
        {
            const char* why;
            {
                const bind::LevelScope scope(index);
                if (Environment* environment = GetEnvironment())
                    environment->CreateGroup(l.group);
                why = scope.Refusal();
            }
            if (why) {
                FreeGroup(l);
                NotDrawable(l, root, index, level, why);
                return;
            }
            GiveNeutralColors(l);
            // Queries of it (a stand-in in its root's slot) answer nothing.
            bind::GiveEmptyBsp(l.group);
            l.state = LevelState::kReady;
            ++g_counters.made;
        }

        void __cdecl Postload(void* arg)
        {
            auto* group = static_cast<CMapObjGroup*>(arg);
            const auto it = g_byGroup.find(group);
            stock::AsyncFileReadDestroyObject(group->m_asyncObjPtr);
            group->m_asyncObjPtr = nullptr;
            if (it == g_byGroup.end())
                return;
            const auto [root, index, level] = it->second.key;
            Build(*it->second.level, root, index, level);
        }
    }

    /// The group object back to the client's heap: its vertex buffers (the list's back pointers into it) first,
    /// through the client's own Clear in its destructor.
    void FreeGroup(Level& l)
    {
        if (!l.group)
            return;
        stock::FreeVB(l.group, nullptr);
        if (l.colors) {
            // The list is ours, not the file's: out of the group before the client's own free, then back to the heap.
            if (l.group->m_colorVertexList == l.colors)
                l.group->m_colorVertexList = nullptr, l.group->m_colorVertexListSize = 0;
            stock::SMemFree(l.colors, "MapObjRead.cpp", 0, 0);
            l.colors = nullptr;
        }
        g_byGroup.erase(l.group);
        stock::FreeMapObjGroup(l.group);
        l.group = nullptr;
        Account(l, -static_cast<int64_t>(l.bytes));
        ++g_counters.freed;
        --g_counters.live;
    }

    /// Starts reading the level's file (at once with `now`); false when it cannot be had.
    bool Load(Level& l, CMapObj* root, uint32_t index, uint32_t level, bool now)
    {
        const OpenTimer timed;
        const uint64_t cap = uint64_t{Current().memoryMb} << 20;
        // A level the cap refused before: its file is not opened again while the cap still holds with every level no
        // one holds freed (they are freed below only when that is enough).
        if (const auto refused = g_refusedSize.find(Key{root, index, level}); refused != g_refusedSize.end()) {
            uint64_t idle = 0;
            for (const auto& [key, other] : g_levels)
                if (&other != &l && !other.refs && other.state == LevelState::kReady && other.group)
                    idle += other.bytes;
            if (g_counters.residentBytes - std::min(idle, g_counters.residentBytes) + refused->second > cap) {
                ++g_counters.budget, ++g_minute.capped, ++g_minute.cappedUnopened;
                return false;
            }
            g_refusedSize.erase(refused);
        }
        const bind::RootSide* side = bind::SideOf(root);
        char name[bind::kNameSize];
        name[0] = 0;
        // The file opened once (SFileOpenFile, what CMap::SafeOpen calls): the same open tells whether it is there.
        SFileImpl* file = nullptr;
        FileState state = FileState::kNone;
        if (const uint32_t id = side ? FileId(*side, index, level) : 0) {
            if (!bind::NameOf(id, "wmo", name)) {
                state = FileState::kUnnamed;
            } else {
                const double before = NowMs();
                state = bind::OpenIfThere(name, reinterpret_cast<void**>(&file)) ? FileState::kPresent : FileState::kAbsent;
                const double took = NowMs() - before;
                g_minute.openMs += took;
                // An open that waited: the paced askings are put off a while (LodOpenBackoffMs), the archives being busy.
                if (took > kWaitedOpenMs) {
                    ++g_minute.slowOpens, g_minute.slowOpenMs += took;
                    if (const int backoff = Live() ? Live()->LodOpenBackoffMs : 0; backoff > 0)
                        g_backoffUntil = GetTickCount64() + static_cast<uint64_t>(backoff);
                }
            }
        }
        if (state != FileState::kPresent) {
            NotDrawable(l, root, index, level, StateName(state));
            return false;
        }
        const uint32_t size = stock::SFileGetFileSize(file, nullptr);
        // Under the cap first by the levels no one holds, the longest idle first (LodKeepSeconds keeps them a while).
        if (g_counters.residentBytes + size > cap) {
            std::vector<std::map<Key, Level>::iterator> idle;
            for (auto it = g_levels.begin(); it != g_levels.end(); ++it)
                if (&it->second != &l && !it->second.refs && it->second.state == LevelState::kReady && it->second.group)
                    idle.push_back(it);
            std::sort(idle.begin(), idle.end(), [](const auto& a, const auto& b) { return a->second.idle > b->second.idle; });
            for (const auto& it : idle) {
                if (g_counters.residentBytes + size <= cap)
                    break;
                FreeGroup(it->second);
                if (g_freedAt.size() > 20000)
                    g_freedAt.clear();
                g_freedAt[it->first] = GetTickCount64();
                ++g_minute.evicted;
                g_levels.erase(it);
            }
        }
        if (g_counters.residentBytes + size > cap) {
            stock::SFileCloseFile(file);
            ++g_counters.budget, ++g_minute.capped;
            if (g_refusedSize.size() > 20000)
                g_refusedSize.clear();
            g_refusedSize[Key{root, index, level}] = size;
            if (!g_toldBudget)
                wxl::Log::Info("map object LOD: memory budget {} MB reached: further levels not loaded", Current().memoryMb);
            g_toldBudget = true;
            return false;
        }
        l.group = stock::AllocMapObjGroup();
        if (!l.group) {
            stock::SFileCloseFile(file);
            NotDrawable(l, root, index, level, "no group object left in the client's heap");
            return false;
        }
        ++g_counters.live;
        g_byGroup[l.group] = {&l, Key{root, index, level}};
        l.group->m_parent = root;
        l.group->m_fileSize = static_cast<int32_t>(size);
        l.group->m_filePtr = stock::SMemAlloc(size, ".\\MapObjRead.cpp", 0, 0);
        Account(l, size);
        l.state = LevelState::kLoading;
        if (now) {
            stock::CMap_SafeRead(name, file, l.group->m_filePtr, size);
            stock::SFileCloseFile(file);
            Build(l, root, index, level);
            return l.state == LevelState::kReady;
        }
        CAsyncObject* object = stock::AsyncFileReadAllocObject();
        object->m_file = file;
        object->m_buffer = l.group->m_filePtr;
        object->m_size = size;
        object->m_userArg = l.group;
        object->m_userPostloadCallback = reinterpret_cast<void*>(&Postload);
        l.group->m_asyncObjPtr = object;
        stock::AsyncFileReadObject(object, 0);
        return true;
    }

    void FreeVertexBuffers(CMapObjGroup* group) { stock::FreeVB(group, nullptr); }
}

namespace wxl_modern_wmo::lod
{
    using namespace wxl_modern_wmo::client;

    bool TexturesLoaded(const CMapObj* root, const CMapObjGroup* group, const char** missing)
    {
        // The client's two textures of each batch's material (SMOMaterial runtime slots 2 and 3), as its draws read them:
        // one not loaded (or purged since) is drawn by the client's default texture, which is green.
        for (uint32_t i = 0; i < static_cast<uint32_t>(group->m_batchListCount); ++i) {
            const uint32_t m = bind::MaterialOf(group->m_batchList[i]);
            if (m >= static_cast<uint32_t>(root->m_materialsCount))
                continue;
            auto* const* textures = reinterpret_cast<CTexture* const*>(&root->m_materialList[m].m_runTimeData[2]);
            // A level's colour texture the client could not name is drawn by its default texture as well.
            if (!textures[0]) {
                if (missing)
                    *missing = "(colour texture not resolved by the client)";
                return false;
            }
            for (int k = 0; k < 2; ++k)
                if (textures[k] && !store::stock::TextureGetGxTex(textures[k], 0, nullptr)) {
                    if (missing)
                        *missing = textures[k]->m_filename;
                    return false;
                }
        }
        return true;
    }
}
