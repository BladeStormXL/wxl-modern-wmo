// SPDX-License-Identifier: GPL-3.0-or-later
// The decal batches of each group, kept by group.

#include "draw/DecalCache.hpp"

#include "bind/Batches.hpp"
#include "draw/Config.hpp"
#include "draw/Decals.hpp"
#include "draw/DrawSettings.hpp"
#include "draw/PassTrace.hpp"

#include "wxl/Log.hpp"

#include <windows.h>

#include <unordered_map>
#include <vector>

namespace wxl_modern_wmo::draw
{
    namespace
    {
        struct Entry
        {
            uint32_t vertices = 0, indices = 0, batches = 0;   // what the entry was made from: a group made again at the address differs
            std::vector<uint8_t> flags;
        };
        std::unordered_map<const client::CMapObjGroup*, Entry> g_entries;
        uint32_t g_lookedThisFrame = 0;
        uint64_t g_frameAt = 0;   // when the count was last set back
        int g_toldLimit = -1;

        /// DecalsPerFrame as it is now (followed at once); 0: no limit (and in the tests).
        uint32_t Limit()
        {
            const ModernWmoDrawSettings* live = Live();
            const int limit = live ? live->DecalsPerFrame : 0;
            if (live && limit != g_toldLimit) {
                g_toldLimit = limit;
                if (limit > 0)
                    wxl::Log::Info("map object decals: at most {} groups a frame looked at for batches lying on another's surface "
                                   "(DecalsPerFrame); a group waiting its turn is drawn without the depth bias until then",
                                   limit);
                else
                    wxl::Log::Info("map object decals: every group looked at for batches lying on another's surface at its first draw "
                                   "(DecalsPerFrame 0)");
            }
            return limit > 0 ? static_cast<uint32_t>(limit) : 0u;
        }
    }

    void DecalsFrame()
    {
        g_lookedThisFrame = 0;
        g_frameAt = GetTickCount64();
    }

    const uint8_t* DecalFlags(const client::CMapObj* root, const client::CMapObjGroup* group)
    {
        if (!group->m_vertexList || !group->m_indices || !group->m_batchList || group->m_batchListCount < 2)
            return nullptr;
        const auto vertices = static_cast<uint32_t>(group->m_vertexListCount), indices = static_cast<uint32_t>(group->m_indicesCount),
                   batches = static_cast<uint32_t>(group->m_batchListCount);
        const auto known = g_entries.find(group);
        if (known != g_entries.end() && known->second.batches == batches && known->second.vertices == vertices &&
            known->second.indices == indices)
            return known->second.flags.data();
        // DecalsPerFrame: the geometry of so many groups read a frame (some 2 to 5 ms for a large group); the others are
        // drawn without the bias this frame and looked at in the next ones, the first drawn first.
        if (const uint32_t limit = Limit(); limit && g_lookedThisFrame >= limit) {
            // No frame told for a quarter of a second (the pass not observed): the count is set back by the clock.
            if (GetTickCount64() - g_frameAt > 250)
                DecalsFrame();
            else
                return nullptr;
        }
        ++g_lookedThisFrame;
        Entry& e = g_entries[group];
        const trace::Scope timed(trace::Part::kDecals);
        std::vector<decals::Batch> list(batches);
        for (uint32_t b = 0; b < batches; ++b) {
            const client::SMOBatch& batch = group->m_batchList[b];
            const uint32_t material = bind::BatchMaterial(batch, root);
            list[b] = {batch.m_indexStart, batch.m_indexCount,
                       material < static_cast<uint32_t>(root->m_materialsCount) && root->m_materialList[material].m_blendMode != 0};
        }
        e.vertices = vertices, e.indices = indices, e.batches = batches;
        e.flags = decals::Detect(&group->m_vertexList[0].x, vertices, group->m_indices, indices, list.data(), batches);
        return e.flags.data();
    }

    void ForgetDecals(const client::CMapObjGroup* group) { g_entries.erase(group); }
}
