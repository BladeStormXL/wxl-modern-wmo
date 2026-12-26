// SPDX-License-Identifier: GPL-3.0-or-later
// The rules of wxl.gxbuilding (wxl/abi/GxBuilding.h) as a renderer checks them, for the tests: a stand-in that applies the
// header's words, and beside it a renderer's own checks when their sources are given (WXL_GXBUILDING_SOURCES): both must then
// say the same of every call.

#pragma once

#include "wxl/GxBuilding.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace building_rules
{
    /// What a call is told, one of them.
    struct Rules
    {
        virtual ~Rules() = default;
        virtual void Forget() = 0;
        /// The answer of each function; `why` for an INVALID.
        virtual uint32_t Building(const WXL_GxBuilding& building, std::string& why) = 0;
        virtual uint32_t Group(const WXL_GxBuildingGroup& group, std::string& why) = 0;
        virtual uint32_t Place(const WXL_GxBuildingPlace& place, std::string& why) = 0;
        virtual uint32_t Frame(const WXL_GxBuildingFrame& frame, std::string& why) = 0;
        virtual void Gone(int kind, uint32_t number) = 0;   ///< 0 a building, 1 a group, 2 a place
        /// The groups whose bit the renderer has set: a frame has no other drawn.
        virtual void Ready(const std::set<uint32_t>& groups) = 0;
    };

    /// A renderer's own checks, or null: not built in.
    Rules* Real();

    class StandIn final : public Rules
    {
    public:
        void Forget() override { m_buildings.clear(), m_groups.clear(), m_places.clear(); }

        uint32_t Building(const WXL_GxBuilding& b, std::string& why) override
        {
            if (b.structSize < sizeof b || b.number >= WXL_GX_BUILDING_MAX_BUILDINGS || b.materialCount > WXL_GX_BUILDING_MAX_MATERIALS ||
                b.ambientCount > WXL_GX_BUILDING_MAX_AMBIENTS || (b.materialCount && !b.materials) || (b.ambientCount && !b.ambients))
                return No(why, "a building's counts");
            for (uint32_t i = 0; i < b.materialCount; ++i)
                for (const char* name : b.materials[i].pictures)
                    if (name && !Named(name))
                        return No(why, std::string("the picture ") + name);
            Drop(b.number);
            m_buildings[b.number] = b.materialCount;
            return WXL_GX_BUILDING_OK;
        }

        uint32_t Group(const WXL_GxBuildingGroup& g, std::string& why) override
        {
            const auto building = m_buildings.find(g.building);
            if (g.structSize < sizeof g || g.number >= WXL_GX_BUILDING_MAX_GROUPS || building == m_buildings.end())
                return No(why, "a group's number or building");
            if (g.batchCount)
            {
                if (!g.vertexCount || (g.indexBytes != 2 && g.indexBytes != 4) || g.colourCount > 2 || g.coordinateCount > 4 ||
                    g.doorBatches > g.batchCount || !g.positions || !g.normals || !g.indices || !g.batches)
                    return No(why, "a group's counts and lists");
                for (uint32_t i = 0; i < g.colourCount; ++i)
                    if (!g.colours[i])
                        return No(why, "colours");
                for (uint32_t i = 0; i < g.coordinateCount; ++i)
                    if (!g.coordinates[i])
                        return No(why, "coordinates");
                const uint64_t bytes = uint64_t{g.vertexCount} * (24 + 4 * g.colourCount + 8 * g.coordinateCount + (g.weights ? 4 : 0)) +
                                       uint64_t{g.indexCount} * g.indexBytes + 16ull * g.batchCount + 64;
                if (bytes > WXL_GX_BUILDING_MAX_GROUP_BYTES)
                    return No(why, "a group's bytes");
                for (uint32_t i = 0; i < g.batchCount; ++i)
                {
                    const WXL_GxBuildingBatch& b = g.batches[i];
                    if (b.indexCount % 3 || b.indexCount > WXL_GX_BUILDING_MAX_BATCH_INDICES || b.firstIndex > g.indexCount ||
                        b.indexCount > g.indexCount - b.firstIndex || b.material >= building->second || (b.flags & ~1u))
                        return No(why, "a batch");
                    for (uint32_t k = b.firstIndex; k < b.firstIndex + b.indexCount; ++k)
                    {
                        uint32_t index = 0;
                        std::memcpy(&index, static_cast<const uint8_t*>(g.indices) + size_t{k} * g.indexBytes, g.indexBytes);
                        if (index >= g.vertexCount)
                            return No(why, "an index");
                    }
                }
                for (uint32_t i = 0; i < 3 * g.vertexCount; ++i)
                    if (!std::isfinite(g.positions[i]))
                        return No(why, "a position");
            }
            m_groups[g.number] = g.building;
            return WXL_GX_BUILDING_OK;
        }

        uint32_t Place(const WXL_GxBuildingPlace& p, std::string& why) override
        {
            const float(&m)[16] = p.matrix;
            if (p.structSize < sizeof p || p.number >= WXL_GX_BUILDING_MAX_PLACES || !m_buildings.count(p.building))
                return No(why, "a place's number or building");
            for (const float value : m)
                if (!std::isfinite(value))
                    return No(why, "a matrix");
            const auto dot = [](const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
            const float *x = m, *y = m + 4, *z = m + 8, size = dot(x, x), most = size * 0.02f;
            const float cross[3] = {x[1] * y[2] - x[2] * y[1], x[2] * y[0] - x[0] * y[2], x[0] * y[1] - x[1] * y[0]};
            if (m[3] != 0 || m[7] != 0 || m[11] != 0 || m[15] != 1 || !(size > 0) || std::fabs(dot(y, y) - size) > most ||
                std::fabs(dot(z, z) - size) > most || std::fabs(dot(x, y)) > most || std::fabs(dot(y, z)) > most ||
                std::fabs(dot(z, x)) > most || !(dot(cross, z) > 0))
                return No(why, "a matrix");
            m_places[p.number] = p.building;
            return WXL_GX_BUILDING_OK;
        }

        uint32_t Frame(const WXL_GxBuildingFrame& f, std::string& why) override
        {
            const auto colour = [](const float(&c)[3]) {
                return std::all_of(c, c + 3, [](float v) { return v >= 0.0f && v <= 1.0f; });
            };
            if (f.structSize < sizeof f || (f.flags & ~1u) || !colour(f.windowSunColour) || !colour(f.windowAmbient) || f.drawCount > f.visibleCount ||
                f.visibleCount > WXL_GX_BUILDING_MAX_VISIBLE || f.glowCount > WXL_GX_BUILDING_MAX_GLOWS || (f.visibleCount && !f.visible) ||
                (f.glowCount && !f.glows))
                return No(why, "a frame's values");
            if (f.light && (!colour(f.light->sunColour) || !colour(f.light->skyAmbient) || !colour(f.light->horizonAmbient) || !colour(f.light->groundAmbient)))
                return No(why, "a frame's light");
            std::set<std::pair<uint32_t, uint32_t>> seen;
            for (uint32_t i = 0; i < f.visibleCount; ++i)
            {
                const WXL_GxBuildingVisible& v = f.visible[i];
                const auto place = m_places.find(v.place), group = m_groups.find(v.group);
                if (place == m_places.end() || group == m_groups.end() || place->second != group->second || (v.marks & ~3u) ||
                    !seen.insert({v.place, v.group}).second)
                    return No(why, "a visible group");
                if (i < f.drawCount && !m_ready.count(v.group))
                    return No(why, "a group to draw that is not ready");
            }
            for (uint32_t i = 0; i < f.glowCount; ++i)
                if (const auto b = m_buildings.find(f.glows[i].building); b == m_buildings.end() || f.glows[i].material >= b->second)
                    return No(why, "a glow");
            return WXL_GX_BUILDING_OK;
        }

        void Gone(int kind, uint32_t number) override
        {
            if (kind == 0)
                Drop(number);
            else
                (kind == 1 ? m_groups : m_places).erase(number);
        }

        void Ready(const std::set<uint32_t>& groups) override { m_ready = groups; }

    private:
        static uint32_t No(std::string& why, std::string what) { return why = std::move(what), WXL_GX_BUILDING_INVALID; }
        static bool Named(const std::string& name)
        {
            const size_t at = name.find_last_of(".\\/");
            return !name.empty() && name.size() <= WXL_GX_BUILDING_MAX_NAME_BYTES && at != name.npos && name[at] == '.' && at + 1 < name.size();
        }
        void Drop(uint32_t building)
        {
            m_buildings.erase(building);
            for (auto* of : {&m_groups, &m_places})
                std::erase_if(*of, [&](const auto& entry) { return entry.second == building; });
        }

        std::map<uint32_t, uint32_t> m_buildings, m_groups, m_places;   // the materials of one; the building of the others
        std::set<uint32_t> m_ready;
    };
}
