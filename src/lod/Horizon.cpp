// SPDX-License-Identifier: GPL-3.0-or-later
// The horizon's holds on the level groups, by root and group.

#include "lod/Horizon.hpp"

#include "bind/RootSide.hpp"
#include "lod/Config.hpp"
#include "lod/Levels.hpp"
#include "lod/Store.hpp"

#include <map>
#include <utility>

namespace wxl_modern_wmo::lod::horizon
{
    using namespace wxl_modern_wmo::client;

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
                e.bad |= 1u << want;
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

    void Tick(float seconds)
    {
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
}
