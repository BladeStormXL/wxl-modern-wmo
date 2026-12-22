// SPDX-License-Identifier: GPL-3.0-or-later
// The frustum test of a batch (the client's own); the counters of the log.

#include "draw/BatchCull.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/CMapObj.hpp"

#include <windows.h>

namespace wxl_modern_wmo::draw
{
    namespace
    {
        namespace off = ::wxl::offsets;

        // The minute's counters.
        uint64_t g_groups = 0, g_drawsMade = 0, g_logAt = 0;
        uint64_t g_members = 0, g_membersOutside = 0;   // split groups drawn with their family, and left out
        uint64_t g_empty = 0;                            // groups that made no draw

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
            wxl::Log::Info("batch cull: map object groups drawn by the colour pass in the last minute {}, their draws {}; "
                           "batches without a box of their own (newer files) all drawn, as the client draws them; split groups "
                           "reached with their family {}, outside the view it is seen through (not drawn) {}; group draws with no "
                           "batch left to draw {} ({:.1f}%), their buffers and states set as the client sets them",
                           g_groups, g_drawsMade, g_members, g_membersOutside, g_empty,
                           100.0 * double(g_empty) / double(g_groups));
            g_groups = g_drawsMade = g_members = g_membersOutside = 0;
            g_empty = 0;
        }
    }

    bool CullBatch(client::SMOBatch& batch)
    {
        return reinterpret_cast<bool(__cdecl*)(client::SMOBatch*)>(off::CMapObj::CullBatch)(&batch);
    }

    void NoteSplitMember(bool outside)
    {
        ++g_members;
        g_membersOutside += outside;
    }

    void NoteGroupDraws(uint32_t draws)
    {
        ++g_groups;
        g_drawsMade += draws;
        g_empty += draws == 0;
        Log();
    }
}
