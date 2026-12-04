// SPDX-License-Identifier: GPL-3.0-or-later
// The pacing of the level file opens and the minute's line of the store.

#include "lod/StoreState.hpp"

#include "lod/Config.hpp"
#include "lod/LodSettings.hpp"

#include "wxl/Log.hpp"

#include <windows.h>

namespace wxl_modern_wmo::lod::store
{
    /// LodKeepSeconds: how long a level without a hold stays resident (kFreeSeconds in the tests).
    float KeepSeconds()
    {
        const ModernWmoLodSettings* live = Live();
        const float keep = live ? live->LodKeepSeconds : kFreeSeconds;
        return keep >= 0.0f ? keep : kFreeSeconds;
    }

    uint32_t OpensLimit()
    {
        const ModernWmoLodSettings* live = Live();
        const int limit = live ? live->LodOpensPerFrame : 0;
        if (live && limit != g_toldOpens) {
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
                       m.freed, KeepSeconds(), m.evicted, m.capped, Current().memoryMb, m.cappedUnopened, m.waited,
                       Live() ? Live()->LodOpensPerFrame : 0, m.backedOff, Live() ? Live()->LodOpenBackoffMs : 0, g_counters.live,
                       g_counters.residentBytes / 1048576.0);
    }
}
