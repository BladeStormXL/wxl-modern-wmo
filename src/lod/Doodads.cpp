// SPDX-License-Identifier: GPL-3.0-or-later
// The deferral rule, the frame budget and each interior group's place in its MODR list.

#include "lod/Doodads.hpp"

#include "lod/Config.hpp"
#include "lod/Select.hpp"

#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CWorldScene.hpp"
#include "wxl/offsets/World.hpp"

#include <algorithm>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>

namespace wxl_modern_wmo::lod::doodads
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        namespace off = ::wxl::offsets;

        bool g_enabled = false;
        uint32_t g_perFrame = 64, g_left = 0;
        std::unordered_map<const CMapObjDefGroup*, uint32_t> g_resume;
        std::unordered_set<const CMapObjDefGroup*> g_deferred;
        Counters g_counters;

        bool Loading() { return *reinterpret_cast<const int32_t*>(off::CMap::bPreload) != 0; }

        bool Interior(const CMapObj* root, const CMapObjDefGroup* g)
        {
            return g->m_groupNum < static_cast<uint32_t>(root->m_groupInfoCount) && !(root->m_groupInfo[g->m_groupNum].m_flags & 0x48);
        }

        float DistanceSquared(const CAaBox& box, const C3Vector& p)
        {
            const float dx = std::max({box.b.x - p.x, 0.0f, p.x - box.t.x});
            const float dy = std::max({box.b.y - p.y, 0.0f, p.y - box.t.y});
            const float dz = std::max({box.b.z - p.z, 0.0f, p.z - box.t.z});
            return dx * dx + dy * dy + dz * dz;
        }
    }

    void Configure(bool enabled, uint32_t perFrame)
    {
        g_enabled = enabled;
        g_perFrame = std::max(perFrame, 1u);
    }

    bool Enabled() { return g_enabled && Current().enabled; }

    void BeginFrame() { g_left = Loading() ? UINT32_MAX : g_perFrame; }

    bool Deferred(const CMapObj* root, const CMapObjDefGroup* g)
    {
        if (!Enabled() || Loading() || !Interior(root, g))
            return false;
        const C3Vector& player = *reinterpret_cast<const C3Vector*>(off::World::s_currentWorldPos);
        const C3Vector& camera = *reinterpret_cast<const C3Vector*>(off::CWorldScene::s_camPos);
        const float start = Start(Current().thresholds, 1, g->m_sphere.r);
        const bool away = std::min(DistanceSquared(g->m_bbox, player), DistanceSquared(g->m_bbox, camera)) > start * start;
        if (away && g_deferred.insert(g).second)
            ++g_counters.deferredGroups;
        return away;
    }

    uint32_t Resume(const CMapObj* root, const CMapObjDefGroup* g)
    {
        if (!Enabled() || !Interior(root, g))
            return 0;
        const auto it = g_resume.find(g);
        return it == g_resume.end() ? 0 : it->second;
    }

    uint32_t Allowance(const CMapObj* root, const CMapObjDefGroup* g)
    {
        return Enabled() && Interior(root, g) ? g_left : UINT32_MAX;
    }

    void Made(const CMapObjDefGroup* g, uint32_t next, uint32_t count, bool done)
    {
        g_counters.made += count;
        if (g_left != UINT32_MAX)
            g_left -= std::min(g_left, count);
        if (done) {
            g_resume.erase(g);
            g_deferred.erase(g);
        } else {
            g_resume[g] = next;
            ++g_counters.paused;
        }
    }

    void Forget(const CMapObjDefGroup* g)
    {
        g_resume.erase(g);
        g_deferred.erase(g);
    }

    void ForgetAll()
    {
        g_resume.clear();
        g_deferred.clear();
        g_counters = {};
    }

    const Counters& Now() { return g_counters; }
}
