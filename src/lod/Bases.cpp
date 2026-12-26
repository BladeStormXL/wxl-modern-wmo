// SPDX-License-Identifier: GPL-3.0-or-later
// The plan of needed bases, the stand-ins in the roots' slots, their release.

#include "lod/Bases.hpp"

#include "bind/RootSide.hpp"
#include "lod/Config.hpp"
#include "lod/Doodads.hpp"
#include "lod/Environment.hpp"
#include "lod/Levels.hpp"
#include "lod/Select.hpp"
#include "lod/Store.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapDoodadDef.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CWorld.hpp"
#include "wxl/offsets/CWorldScene.hpp"
#include "wxl/offsets/World.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <unordered_set>
#include <utility>

namespace wxl_modern_wmo::lod::bases
{
    using namespace wxl_modern_wmo::client;

    namespace
    {
        namespace off = ::wxl::offsets;

        using Key = std::pair<const CMapObj*, uint32_t>;
        /// A slot standing in: the base object kept aside while the level group is in the slot.
        struct Entry
        {
            CMapObjGroup* kept = nullptr;
            bool held = false;   ///< a reference on level 1
            bool refused = false;
            bool reading = false;   ///< the kept object's read started behind the stand-in
        };
        std::map<Key, Entry> g_entries;
        struct KeyHash
        {
            size_t operator()(const Key& k) const { return std::hash<uintptr_t>()(reinterpret_cast<uintptr_t>(k.first) ^ (k.second * 0x9E3779B1u)); }
        };
        std::unordered_set<Key, KeyHash> g_needed, g_kept, g_seen;
        std::map<Key, float> g_farSince;   ///< the clock when every placement went past the keep distance
        float g_clock = 0.0f;
        C3Vector g_plannedPlayer{}, g_plannedCamera{};
        uint32_t g_sincePlan = 0;
        bool g_planned = false;
        bool g_enabled = false, g_told = false;
        float g_margin = 100.0f;
        Counters g_counters;

        bool DebugMode()
        {
            const int32_t mode = *reinterpret_cast<const int32_t*>(off::CMapObj::s_renderMode);
            return mode >= 0 && mode <= 4;
        }

        float DistanceSquared(const CAaBox& box, const C3Vector& p)
        {
            const float dx = std::max({box.b.x - p.x, 0.0f, p.x - box.t.x});
            const float dy = std::max({box.b.y - p.y, 0.0f, p.y - box.t.y});
            const float dz = std::max({box.b.z - p.z, 0.0f, p.z - box.t.z});
            return dx * dx + dy * dy + dz * dz;
        }

        /// A group index that never stands in: no levels, no level-1 file, or liquid (levels carry none).
        bool AlwaysBase(const CMapObj* root, uint32_t index)
        {
            const bind::RootSide* side = bind::SideOf(root);
            if (!side || side->levels <= 1 || index >= side->groups || !(FileMask(*side, index) & 0x2))
                return true;
            return index < static_cast<uint32_t>(root->m_groupInfoCount) && (root->m_groupInfo[index].m_flags & 0x1000);
        }

        bool Inside(const CAaBox& outer, const CAaBox& box)
        {
            return outer.b.x <= box.t.x && outer.b.y <= box.t.y && outer.b.z <= box.t.z && outer.t.x >= box.b.x &&
                   outer.t.y >= box.b.y && outer.t.z >= box.b.z;
        }

        /// The kept base object read as the client reads a group (its own async read, its Create linking it into the
        /// root's list), the stand-in back in the slot for the time of the call.
        void ReadKept(CMapObj* root, uint32_t index, Entry& e)
        {
            CMapObjGroup* standIn = root->m_mapObjGroupArray[index];
            root->m_mapObjGroupArray[index] = e.kept;
            reinterpret_cast<off::CMapObj::ReadGroup_7D85E0Fn>(off::CMapObj::ReadGroup_7D85E0)(root, nullptr, index, 0);
            root->m_mapObjGroupArray[index] = standIn;
            e.reading = true;
        }

        /// The kept object back in the slot, the level released, the entry gone.
        void SwapBack(CMapObj* root, uint32_t index, std::map<Key, Entry>::iterator it)
        {
            Entry& e = it->second;
            if (e.kept) {
                root->m_mapObjGroupArray[index] = e.kept;
                --g_counters.standing, ++g_counters.restored;
            }
            if (e.held)
                Release(root, index, 1);
            g_entries.erase(it);
        }

        template <class List, class Node>
        Node* NextIn(List& list, Node* node)
        {
            auto* link = reinterpret_cast<decltype(list.m_terminator)*>(reinterpret_cast<uint8_t*>(node) + list.m_linkoffset);
            return (reinterpret_cast<uintptr_t>(link->m_next) & 1) ? nullptr : link->m_next;
        }

        template <class List>
        auto HeadOf(List& list) -> decltype(list.m_terminator.m_next)
        {
            auto* head = list.m_terminator.m_next;
            return (!head || (reinterpret_cast<uintptr_t>(head) & 1)) ? nullptr : head;
        }

        /// A def group's doodads freed as the client frees them with the def group (CMap::PurgeMapObjDefGroup).
        void FreeDoodads(CMapObjDefGroup* g)
        {
            auto& list = g->m_doodadDefLinkList;
            for (CMapBaseObjLink* link = HeadOf(list); link;) {
                CMapBaseObjLink* next = NextIn(list, link);
                auto* doodad = static_cast<CMapDoodadDef*>(link->m_owner);
                reinterpret_cast<void(__cdecl*)(CMapBaseObjLink*)>(off::CMap::FreeBaseObjLink)(link);
                if (!(doodad->m_type & 0x200))
                    reinterpret_cast<void(__cdecl*)(CMapDoodadDef*)>(off::CMapDoodadDef::Purge)(doodad);
                link = next;
            }
        }

        void UnlinkFromRoot(TSLink_CMapObjGroup& link)
        {
            if (!link.m_prevLink)
                return;
            uintptr_t next = reinterpret_cast<uintptr_t>(link.m_next);
            TSLink_CMapObjGroup* after;
            if ((next & 1) || !next)
                after = reinterpret_cast<TSLink_CMapObjGroup*>(next & ~static_cast<uintptr_t>(1));
            else
                after = reinterpret_cast<TSLink_CMapObjGroup*>(reinterpret_cast<uint8_t*>(link.m_next) +
                                                               (reinterpret_cast<uint8_t*>(&link) - reinterpret_cast<uint8_t*>(link.m_prevLink->m_next)));
            after->m_prevLink = link.m_prevLink;
            link.m_prevLink->m_next = link.m_next;
            link.m_prevLink = nullptr, link.m_next = nullptr;
        }

        template <class F>
        void EachDefGroup(const CMapObj* root, uint32_t index, F&& f);

        /// A base nobody needs any more: its def groups' doodads and its data freed, its object kept unread in the slot.
        bool FreeBase(CMapObj* root, uint32_t index)
        {
            CMapObjGroup* group = root->m_mapObjGroupArray[index];
            const auto entry = g_entries.find({root, index});
            if (!group || !(group->m_unkLoadedFlag & 1) || group->m_asyncObjPtr || (entry != g_entries.end() && entry->second.kept))
                return false;
            // One whose level its load refused stays: it would be read again at once, with nothing drawn until then.
            if (const Level* level = Find(root, index, 1); level && level->state == LevelState::kNotDrawable)
                return false;
            if (entry != g_entries.end()) {
                if (entry->second.held)
                    Release(root, index, 1);
                g_entries.erase(entry);
            }
            bool liquid = false;
            EachDefGroup(root, index, [&](CMapObjDefGroup* g) { liquid |= g->m_liquidInstance != nullptr; });
            if (liquid)
                return false;
            EachDefGroup(root, index, [&](CMapObjDefGroup* g) {
                FreeDoodads(g);
                g->m_flags = static_cast<MapObjFlag>(g->m_flags & ~(MAPOBJ_FLAG_GROUP_INIT | MAPOBJ_FLAG_REFS_CREATED));
                doodads::Forget(g);
            });
            const uint32_t bytes = static_cast<uint32_t>(group->m_fileSize);
            UnlinkFromRoot(group->m_asyncLoadLink);
            if (Environment* environment = GetEnvironment())
                environment->GroupCleared(group);
            reinterpret_cast<off::CMapObjGroup::ClearFn>(off::CMapObjGroup::Clear)(group, nullptr);
            ++g_counters.freed;
            g_counters.freedBytes += bytes;
            return true;
        }

        CMapObjDefGroup* DefGroupAt(CMapObjDef* def, uint32_t i)
        {
            auto& groups = def->m_defGroups;
            return groups.m_count == 0xFFFFFFFFu ? groups.m_dynamic.m_data[i] : groups.m_inline[i];
        }

        uint32_t DefGroupCount(const CMapObjDef* def)
        {
            const auto& groups = def->m_defGroups;
            return groups.m_count == 0xFFFFFFFFu ? groups.m_dynamic.m_count : groups.m_count;
        }
    }

    namespace
    {
        template <class F>
        void EachDefGroup(const CMapObj* root, uint32_t index, F&& f)
        {
            auto& hash = *reinterpret_cast<TSHashTable_CMapObjDef_HASHKEY_NONE*>(off::CMap::mapObjDefHash);
            const ptrdiff_t link = hash.m_fulllist.m_linkoffset;
            for (CMapObjDef* def = hash.m_fulllist.m_terminator.m_next; def && !(reinterpret_cast<uintptr_t>(def) & 1);
                 def = reinterpret_cast<TSLink_CMapObjDef*>(reinterpret_cast<uint8_t*>(def) + link)->m_next)
                if (def->m_owner == root)
                    for (uint32_t i = 0, n = DefGroupCount(def); i < n; ++i)
                        if (CMapObjDefGroup* g = DefGroupAt(def, i); g && g->m_groupNum == index)
                            f(g);
        }
    }

    void Age(float seconds) { g_clock += seconds; }

    void Configure(bool enabled, float margin)
    {
        g_enabled = enabled;
        g_margin = std::max(margin, 0.0f);
    }

    bool Active() { return g_enabled && Current().enabled && !DebugMode(); }

    float BaseNearSquared(float radius)
    {
        const Thresholds& t = Current().thresholds;
        const float reach = t.hysteresis * Start(t, 1, radius) + g_margin;
        return reach * reach;
    }

    void Invalidate() { g_planned = false; }

    void Plan(bool force)
    {
        const C3Vector& player = *reinterpret_cast<const C3Vector*>(off::World::s_currentWorldPos);
        const C3Vector& camera = *reinterpret_cast<const C3Vector*>(off::CWorldScene::s_camPos);
        auto moved = [](const C3Vector& a, const C3Vector& b) {
            const float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
            return dx * dx + dy * dy + dz * dz >= kReplanYards * kReplanYards;
        };
        const bool loading = *reinterpret_cast<const int32_t*>(off::CMap::bPreload) != 0;
        if (!force && g_planned && !loading && ++g_sincePlan < kReplanFrames && !moved(player, g_plannedPlayer) &&
            !moved(camera, g_plannedCamera))
            return;
        g_planned = true, g_sincePlan = 0;
        g_plannedPlayer = player, g_plannedCamera = camera;
        ++g_counters.plans;
        g_needed.clear(), g_kept.clear(), g_seen.clear();
        if (!g_told) {
            g_told = true;
            wxl::Log::Info("map object LOD: the bases of buildings drawn only at a level are not read (LodBases); mouse picking "
                           "and the sun glare test pass through those buildings");
        }
        auto& hash = *reinterpret_cast<TSHashTable_CMapObjDef_HASHKEY_NONE*>(off::CMap::mapObjDefHash);
        const ptrdiff_t link = hash.m_fulllist.m_linkoffset;
        for (CMapObjDef* def = hash.m_fulllist.m_terminator.m_next; def && !(reinterpret_cast<uintptr_t>(def) & 1);
             def = reinterpret_cast<TSLink_CMapObjDef*>(reinterpret_cast<uint8_t*>(def) + link)->m_next) {
            const CMapObj* root = def->m_owner;
            if (!root || !bind::SideOf(root))
                continue;
            for (uint32_t i = 0, n = DefGroupCount(def); i < n; ++i) {
                const CMapObjDefGroup* g = DefGroupAt(def, i);
                if (!g)
                    continue;
                const float d = std::min(DistanceSquared(g->m_bbox, player), DistanceSquared(g->m_bbox, camera));
                const Key key{root, g->m_groupNum};
                const float reach = std::sqrt(BaseNearSquared(g->m_sphere.r));
                if (d < reach * reach)
                    g_needed.insert(key);
                if (d < (reach + 2.0f * g_margin) * (reach + 2.0f * g_margin))
                    g_kept.insert(key);
                g_seen.insert(key);
            }
        }
        // The bases past the keep distance for kFreeSeconds: freed (their level stands in again at the next walk).
        for (const Key& key : g_seen) {
            if (g_kept.count(key))
                g_farSince.erase(key);
            else
                g_farSince.emplace(key, g_clock);
        }
        for (auto it = g_farSince.begin(); it != g_farSince.end();) {
            if (g_clock - it->second >= kFreeSeconds && !AlwaysBase(it->first.first, it->first.second) &&
                FreeBase(const_cast<CMapObj*>(it->first.first), it->first.second))
                it = g_farSince.erase(it);
            else
                ++it;
        }
    }

    Way Prepare(CMapObj* root, uint32_t index, const CAaBox& box)
    {
        if (!Active() && g_entries.empty())
            return Way::kBase;
        const Key key{root, index};
        const auto it = g_entries.find(key);
        // A kept base made (read behind its stand-in, or read before the placement went far): back in its slot.
        if (it != g_entries.end() && it->second.kept && (it->second.kept->m_unkLoadedFlag & 1)) {
            SwapBack(root, index, it);
            return Way::kBase;
        }
        if (!Active() || index >= 512 || AlwaysBase(root, index) || g_needed.count(key) || (it != g_entries.end() && it->second.refused)) {
            if (it == g_entries.end() || it->second.refused)
                return Way::kBase;
            Entry& e = it->second;
            const bool loading = *reinterpret_cast<const int32_t*>(off::CMap::bPreload) != 0;
            const bool waited = !loading && !*reinterpret_cast<const int32_t*>(off::CMap::s_isStreamingMode) &&
                                Inside(*reinterpret_cast<const CAaBox*>(off::CWorld::s_groupAreaOfInterest), box);
            // On the loading screen, and where the client waits for its reads: its own read, at once.
            if (!e.kept || !Active() || loading || waited) {
                SwapBack(root, index, it);
                return Way::kBase;
            }
            if (!e.reading && !e.kept->m_asyncObjPtr)
                ReadKept(root, index, e);
            return Way::kStanding;
        }
        CMapObjGroup* slot = root->m_mapObjGroupArray[index];
        if (it != g_entries.end() && it->second.kept)
            return Way::kStanding;
        // A base already read, or being read, stays: only an unread one is stood in for.
        if (!slot || (slot->m_unkLoadedFlag & 1) || slot->m_asyncObjPtr)
            return Way::kBase;
        Entry& e = it != g_entries.end() ? it->second : g_entries[key];
        if (!e.held) {
            if (!Acquire(root, index, 1).held) {
                e.refused = true;
                return Way::kBase;
            }
            e.held = true;
        }
        CMapObjGroup* level = Drawable(root, index, 1);
        if (!level) {
            // Asked before its file was read, then refused by its load: it never stands in, the base is read as without levels.
            const Level* l = Find(root, index, 1);
            if (l && l->state != LevelState::kNotDrawable)
                return Way::kWaiting;
            Release(root, index, 1);
            e.held = false, e.refused = true;
            return Way::kBase;
        }
        e.kept = slot;
        root->m_mapObjGroupArray[index] = level;
        ++g_counters.standing;
        return Way::kStanding;
    }

    void Restore(CMapObj* root, uint32_t index)
    {
        const auto it = g_entries.find({root, index});
        if (it != g_entries.end())
            SwapBack(root, index, it);
    }

    void ForgetRoot(const CMapObj* root)
    {
        for (auto it = g_farSince.lower_bound({root, 0}); it != g_farSince.end() && it->first.first == root;)
            it = g_farSince.erase(it);
        for (auto it = g_entries.lower_bound({root, 0}); it != g_entries.end() && it->first.first == root;) {
            Entry& e = it->second;
            if (e.kept) {
                const_cast<CMapObj*>(root)->m_mapObjGroupArray[it->first.second] = e.kept;
                --g_counters.standing;
            }
            it = g_entries.erase(it);
        }
    }

    void Forget()
    {
        g_entries.clear();
        g_needed.clear(), g_kept.clear(), g_seen.clear();
        g_farSince.clear();
        g_clock = 0.0f;
        g_planned = false;
        g_counters = {};
        g_told = false;
    }

    const Counters& Now() { return g_counters; }
}
