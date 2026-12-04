// SPDX-License-Identifier: GPL-3.0-or-later
// The boxes of each group's batches, kept by group; the frustum test of a batch; the counters of the log.

#include "draw/BatchCull.hpp"

#include "draw/PassTrace.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CWorldScene.hpp"

#include <windows.h>

#include <unordered_map>
#include <vector>

namespace wxl_modern_wmo::draw
{
    namespace
    {
        namespace off = ::wxl::offsets;

        struct Entry
        {
            // What the boxes were made from: a group made again at the address differs in one of them.
            const void* batches = nullptr;
            const void* vertices = nullptr;
            const void* indices = nullptr;
            uint32_t batchCount = 0, vertexCount = 0, indexCount = 0;
            std::vector<batchbox::Box> boxes;   // empty: no batch without a box of its own
        };
        std::unordered_map<const client::CMapObjGroup*, Entry> g_entries;

        // The minute's counters.
        uint64_t g_groups = 0, g_tested = 0, g_culled = 0, g_drawsMade = 0, g_drawsSaved = 0, g_noBox = 0, g_logAt = 0;
        uint64_t g_made = 0;   // groups whose boxes were made
        uint64_t g_members = 0, g_membersOutside = 0;   // split groups drawn with their family, and left out
        uint64_t g_empty = 0, g_emptySkipped = 0;       // groups that made no draw, those of them not set up (SkipEmptyGroups)

        void Log()
        {
            const uint64_t now = GetTickCount64();
            if (!g_logAt)
                g_logAt = now + 60000;
            if (now < g_logAt)
                return;
            g_logAt = now + 60000;
            if (!g_groups)
                return;
            const uint64_t before = g_drawsMade + g_drawsSaved;
            wxl::Log::Info("batch cull: map object groups drawn by the colour pass in the last minute {}, their draws {} made as {} "
                           "({:.1f}% fewer); batches without a box of their own (newer files) tested by the box of their vertices {}, "
                           "left out outside the view {} ({:.1f}%), not testable {}; boxes made for {} groups; split groups "
                           "reached with their family {}, outside the view it is seen through (not drawn) {}; group draws with no "
                           "batch left to draw {} ({:.1f}%), {} of them given back before their buffers, states and lights were set "
                           "(SkipEmptyGroups)",
                           g_groups, before, g_drawsMade, before ? 100.0 * double(g_drawsSaved) / double(before) : 0.0, g_tested,
                           g_culled, g_tested ? 100.0 * double(g_culled) / double(g_tested) : 0.0, g_noBox, g_made,
                           g_members, g_membersOutside, g_empty,
                           100.0 * double(g_empty) / double(g_groups), g_emptySkipped);
            g_groups = g_tested = g_culled = g_drawsMade = g_drawsSaved = g_noBox = g_made = g_members = g_membersOutside = 0;
            g_empty = g_emptySkipped = 0;
        }
    }

    const batchbox::Box* BatchBoxes(const client::CMapObjGroup* group)
    {
        if (!group->m_batchList || group->m_batchListCount <= 0 || !group->m_vertexList ||
            !group->m_indices || group->m_vertexListCount <= 0 || group->m_indicesCount <= 0)
            return nullptr;
        const auto batches = static_cast<uint32_t>(group->m_batchListCount), vertices = static_cast<uint32_t>(group->m_vertexListCount),
                   indices = static_cast<uint32_t>(group->m_indicesCount);
        Entry& e = g_entries[group];
        if (e.batches != group->m_batchList || e.vertices != group->m_vertexList || e.indices != group->m_indices ||
            e.batchCount != batches || e.vertexCount != vertices || e.indexCount != indices) {
            e.batches = group->m_batchList, e.vertices = group->m_vertexList, e.indices = group->m_indices;
            e.batchCount = batches, e.vertexCount = vertices, e.indexCount = indices;
            e.boxes.clear();
            bool needed = false;
            for (uint32_t b = 0; b < batches && !needed; ++b)
                needed = (group->m_batchList[b].m_flags & 0x2) != 0;
            if (needed) {
                const trace::Scope timed(trace::Part::kBoxes);
                std::vector<batchbox::Range> ranges(batches);
                for (uint32_t b = 0; b < batches; ++b)
                    ranges[b] = {group->m_batchList[b].m_indexStart, group->m_batchList[b].m_indexCount};
                e.boxes = batchbox::Make(&group->m_vertexList[0].x, vertices, group->m_indices, indices, ranges.data(), batches);
            }
            ++g_made;
        }
        return e.boxes.empty() ? nullptr : e.boxes.data();
    }

    void ForgetBatchBoxes(const client::CMapObjGroup* group) { g_entries.erase(group); }

    bool CullBatch(client::SMOBatch& batch, const batchbox::Box* boxes, uint32_t index, uint32_t draws)
    {
        if (!(batch.m_flags & 0x2) || !boxes)
            return reinterpret_cast<bool(__cdecl*)(client::SMOBatch*)>(off::CMapObj::CullBatch)(&batch);
        const batchbox::Box& b = boxes[index];
        if (!b.valid) {
            ++g_noBox;
            return false;
        }
        ++g_tested;
        client::CAaBox box;
        box.b.x = b.min[0], box.b.y = b.min[1], box.b.z = b.min[2];
        box.t.x = b.max[0], box.t.y = b.max[1], box.t.z = b.max[2];
        if (!reinterpret_cast<off::CWorldScene::FrustumCullFn>(off::CWorldScene::FrustumCull)(&box))
            return false;
        ++g_culled;
        g_drawsSaved += draws;
        return true;
    }

    void NoteSplitMember(bool outside)
    {
        ++g_members;
        g_membersOutside += outside;
    }

    void NoteGroupDraws(uint32_t draws, bool skipped)
    {
        ++g_groups;
        g_drawsMade += draws;
        g_empty += draws == 0, g_emptySkipped += skipped;
        Log();
    }
}
