// SPDX-License-Identifier: GPL-3.0-or-later
// The horizon's holds on the level groups, by root and group.

#include "lod/Horizon.hpp"

#include "bind/RootSide.hpp"
#include "lod/Config.hpp"
#include "lod/Levels.hpp"
#include "lod/Store.hpp"

#include "wxl/Log.hpp"

#include <windows.h>

#include <algorithm>
#include <map>
#include <utility>

namespace wxl_modern_wmo::lod::horizon
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        constexpr float kForgetSeconds = 1.0f;
        constexpr float kRetrySeconds = 1.0f;   // a level the memory cap refused, asked again after

        struct Entry
        {
            uint32_t held = 0, pending = 0;
            uint32_t bad = 0;                     ///< levels that cannot be drawn (bit L)
            float unseen = 0.0f, retry = 0.0f;
        };
        std::map<std::pair<const CMapObj*, uint32_t>, Entry> g_entries;
        Counters g_counters;

        /// The minute's horizon passes: their groups and their time (the line "map object horizon: last minute").
        struct Minute
        {
            uint64_t passes = 0, groups = 0, drawn = 0;   ///< drawn: passes with a group to draw
            uint32_t most = 0;
            double passMs = 0.0, drawMs = 0.0, worstMs = 0.0;
        } g_minute;
        uint64_t g_minuteAt = 0;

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
            if (!m.passes)
                return;
            const double p = static_cast<double>(m.passes);
            wxl::Log::Info("map object horizon: last minute: {} passes, {:.1f} groups a pass ({} at most), {} passes with a group to "
                           "draw; the pass takes {:.4f} ms (worst {:.3f}), of it the groups' draw {:.4f} ms; {} groups live on the "
                           "horizon (held at their coarsest level)",
                           m.passes, static_cast<double>(m.groups) / p, m.most, m.drawn, m.passMs / p, m.worstMs, m.drawMs / p,
                           g_entries.size());
        }

        /// The coarsest level the group has a file at and that can be drawn, 0 when none.
        uint32_t Wanted(const bind::RootSide& side, uint32_t index, uint32_t bad)
        {
            const uint32_t mask = FileMask(side, index) & ~bad;
            for (uint32_t level = side.levels - 1; level >= 1; --level)
                if (mask & (1u << level))
                    return level;
            return 0;
        }
    }

    bool Leveled(const CMapObj* root)
    {
        const bind::RootSide* side = root ? bind::SideOf(root) : nullptr;
        return Current().enabled && side && side->levels > 1;
    }

    CMapObjGroup* Pick(CMapObj* root, uint32_t index)
    {
        const bind::RootSide* side = bind::SideOf(root);
        if (!side || index >= side->groups)
            return nullptr;
        Entry& e = g_entries[{root, index}];
        e.unseen = 0.0f;
        // A pending level that turned out not drawable: given back, the next one down asked.
        if (e.pending) {
            const Level* l = Find(root, index, e.pending);
            if (!l || l->state == LevelState::kNotDrawable) {
                Release(root, index, e.pending);
                e.bad |= 1u << e.pending, e.pending = 0;
                ++g_counters.notDrawable;
            }
        }
        const uint32_t want = Wanted(*side, index, e.bad);
        if (want && e.held != want && e.pending != want && e.retry <= 0.0f) {
            if (e.pending)
                Release(root, index, e.pending);
            e.pending = 0;
            if (Acquire(root, index, want).held)
                e.pending = want;
            else if (const Level* l = Find(root, index, want); l && l->state == LevelState::kNotDrawable)
                e.bad |= 1u << want, ++g_counters.notDrawable;
            else
                e.retry = kRetrySeconds;
        }
        if (e.pending && Drawable(root, index, e.pending)) {
            if (e.held)
                Release(root, index, e.held);
            e.held = e.pending, e.pending = 0;
        }
        return e.held ? Drawable(root, index, e.held) : nullptr;
    }

    void NotePass(uint32_t groups, double passMs, double drawMs)
    {
        ++g_minute.passes;
        g_minute.groups += groups, g_minute.drawn += groups != 0;
        g_minute.most = std::max(g_minute.most, groups);
        g_minute.passMs += passMs, g_minute.drawMs += drawMs;
        g_minute.worstMs = std::max(g_minute.worstMs, passMs);
    }

    void Tick(float seconds)
    {
        MinuteLine();
        for (auto it = g_entries.begin(); it != g_entries.end();) {
            Entry& e = it->second;
            e.unseen += seconds, e.retry -= seconds;
            if (e.unseen > kForgetSeconds) {
                const auto [root, index] = it->first;
                if (e.held)
                    Release(root, index, e.held);
                if (e.pending)
                    Release(root, index, e.pending);
                it = g_entries.erase(it);
                continue;
            }
            ++it;
        }
    }

    void ForgetRoot(const CMapObj* root)
    {
        auto it = g_entries.lower_bound({root, 0});
        while (it != g_entries.end() && it->first.first == root)
            it = g_entries.erase(it);
    }

    void Forget()
    {
        g_entries.clear();
        g_counters = {};
    }

    Counters& Now() { return g_counters; }

    void Summary()
    {
        const Counters& c = g_counters;
        if (c.frames)
            wxl::Log::Info("map object horizon: {} frames, groups drawn at a level {}, at their base already read {}, "
                           "waiting for a level {}, base groups read (no levels) {}; at most {} groups in a frame; {} levels not "
                           "drawable (the next one down asked)",
                           c.frames, c.levels, c.bases, c.loading, c.read, c.mostGroups, c.notDrawable);
        g_counters = {};
    }
}
