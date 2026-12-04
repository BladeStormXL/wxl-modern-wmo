// SPDX-License-Identifier: GPL-3.0-or-later
// The level groups by (root, index, level), node-stable; the async read's callback finds its entry by group.

#include "lod/Store.hpp"

#include "bind/Batches.hpp"
#include "bind/Counts.hpp"
#include "bind/EmptyGroup.hpp"
#include "bind/FileCheck.hpp"
#include "bind/Names.hpp"
#include "bind/LevelBuild.hpp"
#include "bind/RootSide.hpp"
#include "draw/DecalCache.hpp"
#include "draw/PassTrace.hpp"
#include "lod/Bases.hpp"
#include "lod/Doodads.hpp"
#include "lod/Config.hpp"
#include "lod/Draw.hpp"
#include "lod/Horizon.hpp"
#include "lod/Levels.hpp"
#include "ModernWmoSettings.hpp"
#include "native/Natives.hpp"
#include "native/Switches.hpp"

#include "wxl/Log.hpp"
#include <algorithm>
#include <string>
#include <vector>
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/free/A.hpp"
#include "wxl/offsets/free/S.hpp"
#include "wxl/offsets/free/T.hpp"

#include <cstring>
#include <map>
#include <windows.h>
#include <tuple>
#include <unordered_map>

namespace wxl_modern_wmo::lod
{
    using namespace wxl_modern_wmo::gen;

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

        constexpr float kVertexBufferSeconds = 5.0f, kFreeSeconds = 10.0f;
        /// An open of a level file past this many milliseconds waited (the archives are busy with the loader's reads: the
        /// open itself takes 0.2 ms of processor). The value is guessed.
        constexpr double kWaitedOpenMs = 1.0;

        /// LodKeepSeconds: how long a level without a hold stays resident (kFreeSeconds in the tests).
        float KeepSeconds()
        {
            const float keep = native::g_live ? native::g_live->LodKeepSeconds : kFreeSeconds;
            return keep >= 0.0f ? keep : kFreeSeconds;
        }

        using Key = std::tuple<const CMapObj*, uint32_t, uint32_t>;
        std::map<Key, Level> g_levels;
        /// The entry of each level group and its key, for the async read's callback (Postload).
        struct ByGroup
        {
            Level* level = nullptr;
            Key key{};
        };
        std::unordered_map<const CMapObjGroup*, ByGroup> g_byGroup;
        /// The size of the files the memory cap refused, by level: asked again, such a level is refused without its file
        /// opened again while the cap still holds (the levels no one holds would not free enough room).
        std::map<Key, uint32_t> g_refusedSize;
        Counters g_counters;
        bool g_toldBudget = false;
        uint32_t g_toldNotDrawable = 0;

        // LodOpensPerFrame: the level files opened this frame, and the minute's count of the levels that waited.
        uint32_t g_openedThisFrame = 0;
        int g_toldOpens = -1;
        // The levels freed for standing idle, by the time they went: a level made again soon after is the same file read
        // twice (the minute's line says how many and how soon).
        std::map<Key, uint64_t> g_freedAt;
        struct Minute
        {
            uint64_t made = 0, again30 = 0, again60 = 0, again120 = 0, againLater = 0, freed = 0, waited = 0;
            uint64_t slowOpens = 0, backedOff = 0, evicted = 0, capped = 0, cappedUnopened = 0;
            double openMs = 0.0, slowOpenMs = 0.0;
        } g_minute;
        uint64_t g_minuteAt = 0;
        uint64_t g_backoffUntil = 0;   // GetTickCount64: no paced open before (an open waited, LodOpenBackoffMs)

        double NowMs()
        {
            static LARGE_INTEGER frequency{};
            if (!frequency.QuadPart)
                QueryPerformanceFrequency(&frequency);
            LARGE_INTEGER now;
            QueryPerformanceCounter(&now);
            return frequency.QuadPart ? static_cast<double>(now.QuadPart) * 1000.0 / static_cast<double>(frequency.QuadPart) : 0.0;
        }

        uint32_t OpensLimit()
        {
            const int limit = native::g_live ? native::g_live->LodOpensPerFrame : 0;
            if (native::g_live && limit != g_toldOpens) {
                g_toldOpens = limit;
                if (limit > 0)
                    wxl::Log::Info("map object LOD: at most {} level files opened a frame (LodOpensPerFrame); a level past it is asked "
                                   "again the next frame, the level shown held until then", limit);
                else
                    wxl::Log::Info("map object LOD: every level file opened the frame it is asked for (LodOpensPerFrame 0)");
            }
            return limit > 0 ? static_cast<uint32_t>(limit) : 0u;
        }

        void NoteMade(const Key& key)
        {
            ++g_minute.made;
            const auto it = g_freedAt.find(key);
            if (it == g_freedAt.end())
                return;
            const uint64_t age = GetTickCount64() - it->second;
            ++(age < 30000 ? g_minute.again30 : age < 60000 ? g_minute.again60 : age < 120000 ? g_minute.again120 : g_minute.againLater);
            g_freedAt.erase(it);
        }

        void MinuteLine()
        {
            const uint64_t now = GetTickCount64();
            if (!g_minuteAt)
                g_minuteAt = now + 60000;
            if (now < g_minuteAt)
                return;
            g_minuteAt = now + 60000;
            const Minute m = g_minute;
            g_minute = {};
            if (!m.made && !m.freed && !m.waited && !m.backedOff && !m.capped)
                return;
            wxl::Log::Info("map object LOD levels: last minute: {} level files opened in {:.1f} ms, {} of them waiting past {} ms ({:.1f} ms: "
                           "the archives busy with the loader's reads), of them freed before and opened again {} within 30 s, "
                           "{} within 60 s, {} within 120 s, {} later; {} levels freed after {} s without a hold (LodKeepSeconds), {} to "
                           "stay under the memory cap; {} levels refused by the cap ({} MB, LodMemoryMB), {} of them without their file opened "
                           "again; {} askings put off to the next frame (LodOpensPerFrame {}), {} while the opens "
                           "wait (LodOpenBackoffMs {}); {} live, {:.1f} MB resident",
                           m.made, m.openMs, m.slowOpens, kWaitedOpenMs, m.slowOpenMs, m.again30, m.again60, m.again120, m.againLater,
                           m.freed, KeepSeconds(), m.evicted, m.capped, Current().memoryMb, m.cappedUnopened, m.waited, native::g_live ? native::g_live->LodOpensPerFrame : 0, m.backedOff,
                           native::g_live ? native::g_live->LodOpenBackoffMs : 0, g_counters.live, g_counters.residentBytes / 1048576.0);
        }

        void Account(Level& l, int64_t bytes)
        {
            g_counters.residentBytes = static_cast<uint64_t>(static_cast<int64_t>(g_counters.residentBytes) + bytes);
            if (g_counters.residentBytes > g_counters.peakBytes)
                g_counters.peakBytes = g_counters.residentBytes;
            l.bytes = bytes > 0 ? static_cast<uint32_t>(bytes) : 0;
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
                bind::LevelScope scope;
                native::CMapObjGroup_Create(l.group, nullptr);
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

        /// Starts reading the level's file (at once with `now`); false when it cannot be had.
        bool Load(Level& l, CMapObj* root, uint32_t index, uint32_t level, bool now)
        {
            const draw::trace::Scope timed(draw::trace::Part::kLevelOpen);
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
                        if (const int backoff = native::g_live ? native::g_live->LodOpenBackoffMs : 0; backoff > 0)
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
    }

    Hold Acquire(CMapObj* root, uint32_t index, uint32_t level, bool now, bool paced)
    {
        if (!root || !level)
            return {};
        ++g_counters.asked;
        const Key key{root, index, level};
        auto it = g_levels.find(key);
        if (it == g_levels.end()) {
            // LodOpensPerFrame: opening a file (finding it in the archives, its buffer, its read queued) takes 0.2 to 0.4 ms,
            // and a turn of the camera or a new district asks for a hundred at once.
            if (paced && !now) {
                if (const uint32_t limit = OpensLimit(); limit && g_openedThisFrame >= limit) {
                    ++g_minute.waited;
                    return {nullptr, false, true};
                }
                // An open waited a moment ago (the loader reads: an entry into the world, a new district): none until
                // LodOpenBackoffMs passed, so that the draw does not wait on each file in turn.
                if (g_backoffUntil && GetTickCount64() < g_backoffUntil) {
                    ++g_minute.backedOff;
                    return {nullptr, false, true};
                }
            }
            ++g_openedThisFrame;
            NoteMade(key);
            Level fresh;
            it = g_levels.emplace(key, fresh).first;
            if (!Load(it->second, root, index, level, now) && it->second.state != LevelState::kNotDrawable) {
                g_levels.erase(it);   // the cap: asked again later
                return {};
            }
        }
        Level& l = it->second;
        if (l.state == LevelState::kNotDrawable)
            return {};
        ++l.refs;
        l.idle = 0.0f;
        return {l.state == LevelState::kReady ? l.group : nullptr, true};
    }

    void Release(const CMapObj* root, uint32_t index, uint32_t level)
    {
        const auto it = g_levels.find(Key{root, index, level});
        if (it != g_levels.end() && it->second.refs)
            --it->second.refs;
    }

    const Level* Find(const CMapObj* root, uint32_t index, uint32_t level)
    {
        const auto it = g_levels.find(Key{root, index, level});
        return it == g_levels.end() ? nullptr : &it->second;
    }

    CMapObjGroup* Drawable(const CMapObj* root, uint32_t index, uint32_t level)
    {
        const auto it = g_levels.find(Key{root, index, level});
        if (it == g_levels.end() || it->second.state != LevelState::kReady || !it->second.group)
            return nullptr;
        Level& l = it->second;
        if (!l.textured) {
            if (!TexturesLoaded(root, l.group))
                return nullptr;
            l.textured = true;
        }
        return l.group;
    }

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
                if (textures[k] && !stock::TextureGetGxTex(textures[k], 0, nullptr)) {
                    if (missing)
                        *missing = textures[k]->m_filename;
                    return false;
                }
        }
        return true;
    }

    void Tick(float seconds)
    {
        horizon::Tick(seconds);
        g_openedThisFrame = 0;
        MinuteLine();
        for (auto it = g_levels.begin(); it != g_levels.end();) {
            Level& l = it->second;
            if (l.group && l.state == LevelState::kReady) {
                l.group->m_timer += seconds;
                if (l.group->m_timer > kVertexBufferSeconds && l.group->m_vertsBlock) {
                    stock::FreeVB(l.group, nullptr);
                    ++g_counters.vertexBuffersFreed;
                }
            }
            if (!l.refs && l.state != LevelState::kNotDrawable) {
                l.idle += seconds;
                if (l.idle > KeepSeconds()) {
                    FreeGroup(l);
                    if (g_freedAt.size() > 20000)
                        g_freedAt.clear();
                    g_freedAt[it->first] = GetTickCount64();
                    ++g_minute.freed;
                    it = g_levels.erase(it);
                    continue;
                }
            }
            ++it;
        }
    }

    void ReleaseRoot(const CMapObj* root)
    {
        // The slots standing in hold level groups of the root: their base objects back first.
        bases::ForgetRoot(root);
        horizon::ForgetRoot(root);
        auto it = g_levels.lower_bound(Key{root, 0, 0});
        while (it != g_levels.end() && std::get<0>(it->first) == root) {
            FreeGroup(it->second);
            it = g_levels.erase(it);
        }
        // Another root made at the address is not this one.
        auto freed = g_freedAt.lower_bound(Key{root, 0, 0});
        while (freed != g_freedAt.end() && std::get<0>(freed->first) == root)
            freed = g_freedAt.erase(freed);
        auto refused = g_refusedSize.lower_bound(Key{root, 0, 0});
        while (refused != g_refusedSize.end() && std::get<0>(refused->first) == root)
            refused = g_refusedSize.erase(refused);
    }

    Counters Now() { return g_counters; }

    void Summary()
    {
        horizon::Summary();
        if (const uint32_t blended = bind::GetCounts().blendedLast)
            wxl::Log::Info("map objects: {} blended batch draws (blend mode past alpha key) after their group's others, depth not written",
                           blended);
        const Counters& c = g_counters;
        if (!c.asked)
            return ResetDraws();
        const bind::Counts& counts = bind::GetCounts();
        wxl::Log::Info("map object LOD: {} roots with levels ({} with MGI2, not applied), {} level groups made, {} not drawable "
                       "(MOVX {}, portals {}, files {}, other {}), {} refused by the {} MB cap; resident {:.1f} MB, peak {:.1f} MB",
                       counts.lodRoots, counts.lodGroupInfo2, c.made, c.notDrawable, c.movx, c.portals, c.files, c.other, c.budget,
                       Current().memoryMb, c.residentBytes / 1048576.0, c.peakBytes / 1048576.0);
        const DrawCounters& d = Draws();
        wxl::Log::Info("map object LOD: groups drawn at the base {}, at levels 1 / 2 / 3 / 4+ {} / {} / {} / {}, {} of them "
                       "while their level loads (a lower level or the base); {} interior groups not drawn at their level, "
                       "in {} roots",
                       d.base, d.levels[1], d.levels[2], d.levels[3], d.levels[4] + d.levels[5] + d.levels[6] + d.levels[7],
                       d.loading, d.skipped, d.rootsDropping);
        if (Current().fadeSeconds > 0.0f || d.fadesStarted) {
            wxl::Log::Info("map object LOD cross-fade ({} s, band {} yards): {} started, {} ended, {} turned round, {} replaced, "
                           "{} cut (the level going out not drawable), {} refused (client without shaders); {} group draws in a "
                           "cross-fade (the level holding most of the share drawn whole)",
                           Current().fadeSeconds, Current().bandYards, d.fadesStarted, d.fadesEnded, d.fadesReversed,
                           d.fadesReplaced, d.fadesCut, d.fadesRefusedNoShaders, d.fades);
        }
        if (d.frames) {
            const double f = static_cast<double>(d.frames);
            wxl::Log::Info("map object LOD transitions: a frame, groups whose level moved {:.2f}, of them with the player still and the "
                           "camera alone moving {:.2f} (the camera turning: 0, but for a zoom); groups at two levels "
                           "{:.1f}, at rest in a band {:.1f}; steps held back by the fade's pace {:.2f}, by a level not ready {:.2f}; "
                           "levels taken at once on coming into view {:.2f} (distance by the camera's target less its orbit, band {} yd or {} of the start, pace {} s)",
                           d.moved / f, d.movedCameraOnly / f, d.fades / f, d.resting / f, d.timed / f, d.held / f, d.snapped / f,
                           Current().bandYards, Current().bandShare,
                           Current().fadeSeconds);
            wxl::Log::Info("map object LOD jumps: levels that came ready while the level shown waited for them {} ({:.2f} a frame), "
                           "the level shown then {:.2f} levels short of its distance's on average, caught up at the fade's pace "
                           "(the pop before a fade; levels asked for {} yards ahead)",
                           d.late, d.late / f, d.late ? d.lateGap / static_cast<double>(d.late) : 0.0, Current().preloadYards);
        }
        if (d.missingTexture) {
            std::string first;
            for (const auto& [root, file] : MissingTextures())
                first += (first.empty() ? "" : "; ") + root + ": " + file;
            wxl::Log::Info("map object LOD: level batches drawn with a missing texture {} times (held back: the base or the level before "
                           "was drawn instead of the client's green default); first file by root: {}",
                           d.missingTexture, first);
        }
        if (const draw::DecalCounters& dc = draw::DecalCountersNow(); dc.groups)
            wxl::Log::Info("map objects: {} groups looked at for batches lying on another's surface ({} batches, {} drawn with the depth bias); "
                           "{} group draws made without the bias while their group waited its turn (DecalsPerFrame)",
                           dc.groups, dc.batches, dc.flagged, dc.waited);
        if (const LevelPathTime t = PathTime(); t.timedFrames)
            wxl::Log::Info("map object LOD: the level path takes {:.1f} microseconds a frame on average ({:.0f} groups a frame, {:.3f} "
                           "microseconds a group; {} frames timed, one in eight)",
                           t.microsecondsPerFrame, t.groupsPerFrame, t.groupsPerFrame > 0 ? t.microsecondsPerFrame / t.groupsPerFrame : 0.0,
                           t.timedFrames);
        ResetDraws();
        if (const bases::Counters& b = bases::Now(); b.made || b.refused || b.freed)
            wxl::Log::Info("map object LOD: group bases not read {} (standing now {}), read again as a placement neared {} "
                           "({} behind their level), freed far away {} ({:.1f} MB, {} doodads), level 1 not drawable {}",
                           b.made, b.standing, b.restored, b.readBehind, b.freed, b.freedBytes / 1048576.0, b.doodadsFreed, b.refused);
        if (const doodads::Counters& d = doodads::Now(); d.deferredGroups)
            wxl::Log::Info("map object LOD: interior groups whose doodads waited {}, doodads made {} ({} frames the budget ran out)",
                           d.deferredGroups, d.made, d.paused);
        const uint64_t resident = c.residentBytes;
        const uint32_t live = c.live;
        g_counters = {};
        g_counters.residentBytes = g_counters.peakBytes = resident;
        g_counters.live = live;
        g_toldBudget = false;
    }

    void Forget()
    {
        for (auto& [key, l] : g_levels)
            FreeGroup(l);
        g_levels.clear();
        g_byGroup.clear();
        g_refusedSize.clear();
        ForgetStates();
        ResetDraws();
        bases::Forget();
        doodads::ForgetAll();
        horizon::Forget();
        g_counters = {};
        g_toldBudget = false;
        g_toldNotDrawable = 0;
    }
}
