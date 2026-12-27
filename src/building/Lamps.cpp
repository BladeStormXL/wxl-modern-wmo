// SPDX-License-Identifier: GPL-3.0-or-later
// The buildings' lamps kept by root and placement, chosen and told.

#include "building/Lamps.hpp"

#include "bind/GroupChunks.hpp"
#include "bind/Placement.hpp"
#include "bind/RootSide.hpp"
#include "building/LampRecords.hpp"
#include "lod/Store.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CWorldScene.hpp"

#include <windows.h>

#include <algorithm>
#include <cstring>
#include <format>
#include <unordered_map>

namespace wxl_modern_wmo::building::lamps
{
    using namespace wxl_modern_wmo::client;

    namespace
    {
        namespace off = ::wxl::offsets;

        constexpr uint32_t kGroupMade = 0x1;   ///< CMapObjGroup::m_unkLoadedFlag
        /// Of more lamps than a source may have the nearest are told, chosen again once the eye is this far from where they were.
        constexpr float kChooseAgain = 8.0f;

        const wxl::GxLamps* FindService()
        {
            static const wxl::Service<wxl::GxLamps> service;
            return service.Get();
        }

        struct Standing
        {
            const CMapObjDef* def = nullptr;
            // As its lamps were made: 0 for `made` has them made again.
            float matrix[16] = {};
            int32_t set = 0;
            uint16_t extra[3] = {};
            bool hidden = false;
            uint32_t made = 0;
            std::vector<WXL_GxLamp> lamps;
        };

        struct Building
        {
            bool byRoot = false;           ///< the root has the list of the building: its groups' are not read
            uint32_t version = 1;          ///< another one once a group brought a lamp
            std::vector<FileLamp> lamps;
            std::vector<Standing> places;
        };

        bool g_started = false;
        bool g_on = false;                 // the renderer is there: the maps below are kept
        std::unordered_map<const CMapObj*, Building> g_buildings;            // of newer clients, each with a placement
        std::unordered_map<const CMapObjDef*, const CMapObj*> g_places;
        std::vector<Building*> g_lit;      // those with lamps
        bool g_litStale = false;
        bool g_changed = false;            // lamps came or went since the list was made

        std::vector<WXL_GxLamp> g_all, g_nearest;
        std::vector<std::pair<float, uint32_t>> g_order;
        C3Vector g_chosenAt{};

        bool g_due = false;                // the list is to be told
        uint32_t g_session = 0, g_held = 0;   // of the renderer: its session, and the lamps it has of ours in it
        bool g_toldRefused = false;
        Counters g_counters;

        uint64_t ClockNow()
        {
            LARGE_INTEGER t;
            QueryPerformanceCounter(&t);
            return static_cast<uint64_t>(t.QuadPart);
        }

        double ClockMs(uint64_t ticks)
        {
            LARGE_INTEGER hz;
            QueryPerformanceFrequency(&hz);
            return static_cast<double>(ticks) * 1000.0 / static_cast<double>(hz.QuadPart);
        }

        std::vector<WXL_GxLamp>& List() { return g_all.size() > WXL_GX_LAMPS_MAX_LAMPS ? g_nearest : g_all; }

        void ReadGroup(Building& building, const CMapObjGroup* group)
        {
            uint8_t *begin, *end;
            if (building.byRoot || !group->m_filePtr ||
                !bind::MogpData(static_cast<uint8_t*>(group->m_filePtr), static_cast<uint32_t>(group->m_fileSize), begin, end))
                return;
            const bool none = building.lamps.empty();
            if (!GroupLamps({begin, end}, building.lamps))
                return;
            ++building.version;
            g_litStale |= none;
        }

        /// The groups of a root made before it was followed, its far levels too.
        void ReadGroups(Building& building, const CMapObj* root, const bind::RootSide& side)
        {
            const size_t count = std::min<size_t>(static_cast<size_t>(std::max(0, root->m_groupInfoCount)), std::size(root->m_mapObjGroupArray));
            for (size_t i = 0; i < count && !building.byRoot; ++i)
            {
                if (const CMapObjGroup* group = root->m_mapObjGroupArray[i]; group && group->m_unkLoadedFlag & kGroupMade)
                    ReadGroup(building, group);
                for (uint32_t level = 1; level < side.levels; ++level)
                    if (const lod::Level* distant = lod::Find(root, static_cast<uint32_t>(i), level); distant && distant->group && distant->state == lod::LevelState::kReady)
                        ReadGroup(building, distant->group);
            }
        }

        void Follow(const CMapObjDef* def, const CMapObj* root)
        {
            const bind::RootSide* side = bind::SideOf(root);
            if (!side)
                return;   // of the client's own layout: MOLT alone, which its vertex colours have
            if (const auto at = g_places.find(def); at != g_places.end())
            {
                if (at->second == root)
                    return;
                PlaceFreed(def);
            }
            const auto [at, first] = g_buildings.try_emplace(root);
            Building& building = at->second;
            if (first)
            {
                building.byRoot = root->m_pWmoData &&
                                  RootLamps({static_cast<const uint8_t*>(root->m_pWmoData), static_cast<size_t>(std::max(0, root->m_wmoFileSize))}, building.lamps);
                ReadGroups(building, root, *side);
            }
            building.places.emplace_back().def = def;
            g_places[def] = root;
            g_litStale = true;
        }

        /// The renderer came: what stands in the world already.
        void Begin()
        {
            g_on = g_due = g_changed = true;
            const auto& defs = reinterpret_cast<const TSHashTable_CMapObjDef_HASHKEY_NONE*>(off::CMap::mapObjDefHash)->m_fulllist;
            for (const CMapObjDef* def = defs.m_terminator.m_next; def && !(reinterpret_cast<uintptr_t>(def) & 1);)
            {
                if (def->m_owner && static_cast<uint32_t>(def->m_flags) & MAPOBJ_FLAG_PREPARED)
                    Follow(def, def->m_owner);
                def = reinterpret_cast<const TSLink_CMapObjDef*>(reinterpret_cast<const uint8_t*>(def) + defs.m_linkoffset)->m_next;
            }
        }

        /// It went: nothing is kept. What it holds of ours in its session is still known.
        void End()
        {
            g_on = false;
            g_buildings = {}, g_places = {};
            g_lit = {};
            g_all = {}, g_nearest = {};
            g_order = {};
            g_litStale = false;
        }

        /// Whether a placement shows what is of doodad set `set`, by the client's rule for its models: the default set always, its
        /// own, and its three extra ones.
        bool Shows(const Standing& place, uint32_t set)
        {
            return set == 0 || static_cast<int32_t>(set) == place.set ||
                   std::any_of(std::begin(place.extra), std::end(place.extra), [&](uint16_t extra) { return extra == set; });
        }

        /// A placement's lamps made again when something of it is another one.
        bool Refresh(const Building& building, Standing& place)
        {
            const CMapObjDef& def = *place.def;
            static_assert(sizeof def.m_mat == sizeof place.matrix && sizeof def.m_doodadSetOverrides == sizeof place.extra);
            // CMapObjDef::UpdateMatrix 0x007B67B0 and UpdatePos 0x007B66E0 move it; World::ObjectSetRenderEnabled 0x00783A60 hides it.
            const bool hidden = (static_cast<uint32_t>(def.m_flags) & MAPOBJ_FLAG_DISABLED) != 0;
            if (place.made == building.version && hidden == place.hidden && def.m_doodadSet == place.set &&
                !std::memcmp(place.matrix, &def.m_mat, sizeof place.matrix) && !std::memcmp(place.extra, def.m_doodadSetOverrides, sizeof place.extra))
                return false;
            place.made = building.version;
            place.hidden = hidden;
            place.set = def.m_doodadSet;
            std::memcpy(place.matrix, &def.m_mat, sizeof place.matrix);
            std::memcpy(place.extra, def.m_doodadSetOverrides, sizeof place.extra);
            place.lamps.clear();
            if (hidden)
                return true;
            place.lamps.reserve(building.lamps.size());
            const float scale = bind::MatrixScale(def.m_mat);
            for (const FileLamp& light : building.lamps)
                if (WXL_GxLamp lamp; light.good && Shows(place, light.set) && Place(light.lamp, place.matrix, scale, lamp))
                    place.lamps.push_back(lamp);
            return true;
        }

        void Choose(const C3Vector& eye)
        {
            g_chosenAt = eye;
            g_order.clear();
            for (uint32_t i = 0; i < g_all.size(); ++i)
            {
                const float (&at)[3] = g_all[i].place;
                const float x = at[0] - eye.x, y = at[1] - eye.y, z = at[2] - eye.z;
                g_order.emplace_back(x * x + y * y + z * z, i);
            }
            const auto end = g_order.begin() + WXL_GX_LAMPS_MAX_LAMPS;
            std::nth_element(g_order.begin(), end, g_order.end());
            // In the order of the world: the same lamps are the same list.
            std::sort(g_order.begin(), end, [](const auto& a, const auto& b) { return a.second < b.second; });
            g_nearest.clear();
            for (auto at = g_order.begin(); at != end; ++at)
                g_nearest.push_back(g_all[at->second]);
        }

        /// The list made again when lamps came, went or moved, or the eye did past their most. True: it is to be told.
        bool Gather()
        {
            if (g_litStale)
            {
                g_litStale = false;
                g_lit.clear();
                for (auto& [root, building] : g_buildings)
                    if (!building.lamps.empty())
                        g_lit.push_back(&building);
            }
            bool changed = g_changed;
            for (Building* building : g_lit)
                for (Standing& place : building->places)
                    changed |= Refresh(*building, place);
            g_changed = false;

            const auto& eye = *reinterpret_cast<const C3Vector*>(off::CWorldScene::s_camPos);
            const float x = eye.x - g_chosenAt.x, y = eye.y - g_chosenAt.y, z = eye.z - g_chosenAt.z;
            if (!changed && (g_all.size() <= WXL_GX_LAMPS_MAX_LAMPS || x * x + y * y + z * z < kChooseAgain * kChooseAgain))
                return false;
            if (changed)
            {
                g_all.clear();
                for (const Building* building : g_lit)
                    for (const Standing& place : building->places)
                        g_all.insert(g_all.end(), place.lamps.begin(), place.lamps.end());
            }
            if (g_all.size() > WXL_GX_LAMPS_MAX_LAMPS)
                Choose(eye);
            ++g_counters.made;
            g_counters.most = std::max(g_counters.most, static_cast<uint32_t>(g_all.size()));
            return true;
        }

        void Tell(const wxl::GxLamps& service)
        {
            const std::vector<WXL_GxLamp>& list = List();
            const auto count = static_cast<uint32_t>(list.size());
            if (!count && !g_held)
            {
                g_due = false;   // it has none of ours
                return;
            }
            switch (service.Tell(WXL_GX_LAMPS_SOURCE_BUILDINGS, count ? list.data() : nullptr, count))
            {
            case WXL_GX_LAMPS_OK:
                g_due = false;
                g_held = count;
                ++g_counters.lists;
                break;
            case WXL_GX_LAMPS_INVALID:
                g_due = false;   // not again until it is another one
                ++g_counters.refused;
                if (!g_toldRefused)
                    wxl::Log::Warn("lamps: the renderer refused the {} lamps of the buildings: {} (further ones are counted)", count, service.LastError());
                g_toldRefused = true;
                break;
            default:
                ++g_counters.putOff;   // the next frame
            }
        }
    }

    const wxl::GxLamps* (*g_service)() = &FindService;

    void Start() { g_started = true; }

    void PlaceReady(const CMapObjDef* def, const CMapObj* root)
    {
        if (g_on)
            Follow(def, root);
    }

    void PlaceFreed(const CMapObjDef* def)
    {
        if (!g_on)
            return;
        const auto at = g_places.find(def);
        if (at == g_places.end())
            return;
        if (const auto of = g_buildings.find(at->second); of != g_buildings.end())
        {
            std::vector<Standing>& places = of->second.places;
            for (Standing& place : places)
                if (place.def == def)
                {
                    g_changed |= !place.lamps.empty();
                    std::swap(place, places.back());
                    places.pop_back();
                    break;
                }
            if (places.empty())
            {
                g_buildings.erase(of);
                g_litStale = true;
            }
        }
        g_places.erase(at);
    }

    void GroupMade(const CMapObjGroup* group, const CMapObj* root)
    {
        if (!g_on)
            return;
        if (const auto at = g_buildings.find(root); at != g_buildings.end())
            ReadGroup(at->second, group);
    }

    void RootFreed(const CMapObj* root)
    {
        if (!g_on)
            return;
        const auto at = g_buildings.find(root);
        if (at == g_buildings.end())
            return;
        for (const Standing& place : at->second.places)
        {
            g_changed |= !place.lamps.empty();
            g_places.erase(place.def);
        }
        g_buildings.erase(at);
        g_litStale = true;
    }

    void Frame()
    {
        const wxl::GxLamps* service = g_started ? g_service() : nullptr;
        if (!service || !service->Available())
        {
            if (g_on)
                End();
            return;
        }
        const uint64_t start = ClockNow();
        if (!g_on)
            Begin();
        if (const uint32_t session = service->Session(); session != g_session)
        {
            g_session = session;
            g_held = 0;
            g_due = true;
            g_toldRefused = false;
        }
        g_due |= Gather();
        if (g_due)
            Tell(*service);
        const uint64_t took = ClockNow() - start;
        ++g_counters.frames;
        g_counters.ticks += took, g_counters.worst = std::max(g_counters.worst, took);
    }

    const Counters& Now() { return g_counters; }

    std::vector<std::string> Lines(uint32_t map, bool left)
    {
        const Counters& c = g_counters;
        if (!c.frames)
            return {};
        size_t places = 0, records = 0, bad = 0;
        for (const Building* building : g_litStale ? std::vector<Building*>{} : g_lit)
        {
            places += building->places.size(), records += building->lamps.size();
            bad += static_cast<size_t>(std::count_if(building->lamps.begin(), building->lamps.end(), [](const FileLamp& light) { return !light.good; }));
        }
        const auto cones = std::count_if(g_all.begin(), g_all.end(), [](const WXL_GxLamp& lamp) { return (lamp.flags & WXL_GX_LAMP_CONE) != 0; });
        return {std::format("lamps of the buildings on map {} ({}): {} in the world now, {} of them in a cone, at most {}, the renderer has {}; of {} "
                            "buildings with lamps at {} places, {} lights in their files, {} of these not to be told; the list made {} times and told "
                            "{}, refused {}, put off {} ({} frames); {:.4f} ms each frame (worst {:.3f})",
                            map, left ? "left" : "so far", g_all.size(), cones, c.most, g_held, g_lit.size(), places, records, bad, c.made, c.lists,
                            c.refused, c.putOff, c.frames, ClockMs(c.ticks) / static_cast<double>(c.frames), ClockMs(c.worst))};
    }

    void Log(uint32_t map, bool left)
    {
        for (const std::string& line : Lines(map, left))
            wxl::Log::Info("{}", line);
        g_counters = {};
        g_toldRefused &= !left;
    }
}
