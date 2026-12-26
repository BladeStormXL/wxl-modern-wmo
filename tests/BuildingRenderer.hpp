// SPDX-License-Identifier: GPL-3.0-or-later
// A renderer of wxl.gxbuilding that draws nothing: the rules' answer to each call, what it was told copied during the call,
// and the answers a test asks of it.

#pragma once

#include "BuildingRules.hpp"
#include "Check.hpp"

#include "wxl/GxBuilding.hpp"

#include <cstdint>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

#define CHECK(condition) test::Check((condition), #condition)

namespace building_renderer
{
    using Bytes = std::vector<uint8_t>;

    struct Building
    {
        WXL_GxBuilding told;
        std::vector<WXL_GxBuildingMaterial> materials;
        std::vector<std::vector<std::string>> pictures;   // nine a material, "" for none
        std::vector<WXL_GxBuildingAmbient> ambients;
        Bytes volume;
    };
    struct Group
    {
        WXL_GxBuildingGroup told;
        Bytes colours[2], coordinates[4], positions, normals, weights, ambient, indices;
        std::vector<WXL_GxBuildingBatch> batches;
    };
    struct Frame
    {
        WXL_GxBuildingFrame told;
        std::vector<WXL_GxBuildingVisible> visible;
        std::vector<WXL_GxBuildingGlow> glows;
        std::vector<WXL_GxGroundFog> fogs;
        WXL_GxBuildingLight light;
    };

    inline std::map<uint32_t, Building> g_buildings;
    inline std::map<uint32_t, Group> g_groups;
    inline std::map<uint32_t, WXL_GxBuildingPlace> g_places;
    inline std::vector<Frame> g_frames;
    inline std::vector<std::string> g_calls;
    inline std::set<uint32_t> g_ready;
    inline uint32_t g_available = 1, g_session = 1;
    inline uint32_t g_room = WXL_GX_BUILDING_FRAME_BYTES;   // what the frame has left; NewFrame gives it back
    inline bool g_first = true;                             // nothing told in the frame yet: any size is taken
    inline bool g_light = false;                            // the ground told one in this frame
    inline uint32_t g_frameAnswer = WXL_GX_BUILDING_OK;
    inline uint32_t g_refuseGroups = 0;                     // so many of the next groups are wrong
    inline bool g_keep = true;                              // copies kept (the real files' test looks at the answers alone)
    inline uint32_t g_invalid = 0, g_disagreements = 0;
    inline std::string g_why;                               // LastError
    inline building_rules::StandIn g_rules;

    /// The answer of the rules, the same of both.
    template <class Ask>
    uint32_t Rule(Ask&& ask)
    {
        std::string why, other;
        const uint32_t answer = ask(static_cast<building_rules::Rules&>(g_rules), why);
        if (building_rules::Rules* real = building_rules::Real())
            if (const uint32_t second = ask(*real, other); second != answer)
            {
                ++g_disagreements;
                std::printf("the rules disagree: %u (%s) and %u (%s)\n", answer, why.c_str(), second, other.c_str());
            }
        if (answer == WXL_GX_BUILDING_INVALID)
        {
            ++g_invalid;
            g_why = other.empty() ? why : other;
        }
        return answer;
    }
    inline void EachRule(void (building_rules::Rules::*what)())
    {
        (g_rules.*what)();
        if (building_rules::Rules* real = building_rules::Real())
            (real->*what)();
    }

    inline Bytes Copy(const void* from, size_t size)
    {
        const auto* at = static_cast<const uint8_t*>(from);
        return at ? Bytes(at, at + size) : Bytes();
    }

    /// Whether the frame takes this much more.
    inline bool Takes(uint32_t bytes)
    {
        if (bytes > g_room && !g_first)
            return false;
        g_room -= bytes < g_room ? bytes : g_room;
        g_first = false;
        return true;
    }

    inline uint32_t __cdecl Available() { return g_available; }
    inline uint32_t __cdecl Session() { return g_session; }
    inline uint32_t __cdecl Clear()
    {
        g_calls.push_back("clear");
        g_buildings.clear(), g_groups.clear(), g_places.clear(), g_ready.clear();
        EachRule(&building_rules::Rules::Forget);
        return WXL_GX_BUILDING_OK;
    }
    inline uint32_t __cdecl BuildingMade(const WXL_GxBuilding* b)
    {
        if (!Takes(56 + 16 * b->materialCount))
            return WXL_GX_BUILDING_LATER;
        g_calls.push_back("building " + std::to_string(b->number));
        const uint32_t answer = Rule([&](building_rules::Rules& r, std::string& why) { return r.Building(*b, why); });
        if (answer != WXL_GX_BUILDING_OK || !g_keep)
            return answer;
        Building& to = g_buildings[b->number] = {};
        to.told = *b;
        to.materials.assign(b->materials, b->materials + b->materialCount);
        for (const WXL_GxBuildingMaterial& m : to.materials)
        {
            std::vector<std::string>& names = to.pictures.emplace_back();
            for (const char* name : m.pictures)
                names.push_back(name ? name : "");
        }
        to.ambients.assign(b->ambients, b->ambients + b->ambientCount);
        to.volume = Copy(b->volumeAmbient, 4);
        return answer;
    }
    inline uint32_t __cdecl GroupMade(const WXL_GxBuildingGroup* g)
    {
        const uint32_t bytes = g->vertexCount * (24 + 4 * g->colourCount + 8 * g->coordinateCount + (g->weights ? 4 : 0)) + g->indexCount * g->indexBytes +
                               16 * g->batchCount + 64;
        if (!Takes(bytes))
            return WXL_GX_BUILDING_LATER;
        g_calls.push_back("group " + std::to_string(g->number));
        if (g_refuseGroups)
            return --g_refuseGroups, g_why = "a wrong value", WXL_GX_BUILDING_INVALID;
        const uint32_t answer = Rule([&](building_rules::Rules& r, std::string& why) { return r.Group(*g, why); });
        if (answer != WXL_GX_BUILDING_OK || !g_keep)
            return answer;
        g_ready.erase(g->number);
        Group& to = g_groups[g->number] = {};
        to.told = *g;
        const size_t n = g->vertexCount;
        for (uint32_t i = 0; i < g->colourCount; ++i)
            to.colours[i] = Copy(g->colours[i], 4 * n);
        for (uint32_t i = 0; i < g->coordinateCount; ++i)
            to.coordinates[i] = Copy(g->coordinates[i], 8 * n);
        to.positions = Copy(g->positions, 12 * n), to.normals = Copy(g->normals, 12 * n), to.weights = Copy(g->weights, 4 * n);
        to.ambient = Copy(g->ambient, 4), to.indices = Copy(g->indices, size_t{g->indexCount} * g->indexBytes);
        to.batches.assign(g->batches, g->batches + g->batchCount);
        return answer;
    }
    inline uint32_t __cdecl PlaceMade(const WXL_GxBuildingPlace* p)
    {
        g_calls.push_back("place " + std::to_string(p->number));
        const uint32_t answer = Rule([&](building_rules::Rules& r, std::string& why) { return r.Place(*p, why); });
        if (answer == WXL_GX_BUILDING_OK)
            g_places[p->number] = *p;
        return answer;
    }
    inline uint32_t Gone(int kind, const char* what, uint32_t number)
    {
        g_calls.push_back(std::string("gone ") + what + " " + std::to_string(number));
        g_rules.Gone(kind, number);
        if (building_rules::Rules* real = building_rules::Real())
            real->Gone(kind, number);
        if (kind == 0)
        {
            g_buildings.erase(number);
            std::erase_if(g_groups, [&](const auto& g) { return g.second.told.building == number && (g_ready.erase(g.first), true); });
            std::erase_if(g_places, [&](const auto& p) { return p.second.building == number; });
        }
        else if (kind == 1)
            g_groups.erase(number), g_ready.erase(number);
        else
            g_places.erase(number);
        return WXL_GX_BUILDING_OK;
    }
    inline uint32_t __cdecl BuildingGone(uint32_t number) { return Gone(0, "building", number); }
    inline uint32_t __cdecl GroupGone(uint32_t number) { return Gone(1, "group", number); }
    inline uint32_t __cdecl PlaceGone(uint32_t number) { return Gone(2, "place", number); }
    inline uint32_t __cdecl Room() { return g_room; }
    inline uint32_t __cdecl DrawFrame(const WXL_GxBuildingFrame* f)
    {
        if (!f->light && !g_light)
            return g_calls.push_back("no light"), WXL_GX_BUILDING_NO_LIGHT;
        g_calls.push_back("frame");
        if (g_frameAnswer != WXL_GX_BUILDING_OK)
            return g_frameAnswer;
        g_rules.Ready(g_ready);
        if (building_rules::Rules* real = building_rules::Real())
            real->Ready(g_ready);
        const uint32_t answer = Rule([&](building_rules::Rules& r, std::string& why) { return r.Frame(*f, why); });
        if (answer != WXL_GX_BUILDING_OK || !g_keep)
            return answer;
        Frame& to = g_frames.emplace_back();
        to.told = *f;
        to.visible.assign(f->visible, f->visible + f->visibleCount);
        to.glows.assign(f->glows, f->glows + f->glowCount);
        to.light = f->light ? *f->light : wxl::GxBuilding::Light();
        to.fogs.assign(to.light.fogs, to.light.fogs + to.light.fogCount);
        return answer;
    }
    inline uint32_t __cdecl Ready(uint32_t* bits, uint32_t count)
    {
        std::memset(bits, 0, count * 4);
        for (uint32_t number : g_ready)
            bits[number / 32] |= 1u << (number % 32);
        return count;
    }
    inline const char* __cdecl LastError() { return g_why.c_str(); }

    inline const WXL_GxBuildingApi kTable = {sizeof(WXL_GxBuildingApi), WXL_GX_BUILDING_API_VERSION, &Available, &Session, &Clear, &BuildingMade,
                                             &BuildingGone, &GroupMade, &GroupGone, &PlaceMade, &PlaceGone, &Room, &DrawFrame, &Ready, &LastError};
    inline const wxl::GxBuilding* Service()
    {
        static const wxl::GxBuilding service(&kTable);
        return &service;
    }

    inline void NewFrame(uint32_t room = WXL_GX_BUILDING_FRAME_BYTES) { g_room = room, g_first = room == WXL_GX_BUILDING_FRAME_BYTES, g_light = false; }
    inline void NewSession()
    {
        ++g_session;
        g_buildings.clear(), g_groups.clear(), g_places.clear(), g_ready.clear();
        EachRule(&building_rules::Rules::Forget);
    }
    inline void Reset()
    {
        NewSession(), NewFrame();
        g_calls.clear(), g_frames.clear();
        g_available = 1, g_frameAnswer = WXL_GX_BUILDING_OK, g_refuseGroups = 0, g_invalid = 0, g_keep = true;
    }
    /// How many of the calls begin with `what`.
    inline uint32_t Calls(const char* what)
    {
        uint32_t n = 0;
        for (const std::string& call : g_calls)
            n += call.rfind(what, 0) == 0;
        return n;
    }
}
