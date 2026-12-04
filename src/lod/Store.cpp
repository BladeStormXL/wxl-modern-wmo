// SPDX-License-Identifier: GPL-3.0-or-later
// The level groups by (root, index, level), node-stable: asked, released, ticked and freed with their root.

#include "lod/StoreState.hpp"

#include "lod/Bases.hpp"
#include "lod/Doodads.hpp"
#include "lod/Draw.hpp"
#include "lod/Horizon.hpp"

#include <windows.h>

#include <map>
#include <tuple>

namespace wxl_modern_wmo::lod
{
    using namespace wxl_modern_wmo::client;
    using namespace wxl_modern_wmo::lod::store;

    Hold Acquire(CMapObj* root, uint32_t index, uint32_t level, bool now, bool paced)
    {
        if (!root || !level)
            return {};
        ++g_counters.asked;
        const Key key{root, index, level};
        auto it = g_levels.find(key);
        if (it == g_levels.end()) {
            // LodOpensPerFrame: opening a file (finding it in the archives, its buffer, its read queued) takes 0.2 to 0.4 ms,
            // and a turn of the camera or a new district asks for a hundred at once.
            if (paced && !now) {
                if (const uint32_t limit = OpensLimit(); limit && g_openedThisFrame >= limit) {
                    ++g_minute.waited;
                    return {nullptr, false, true};
                }
                // An open waited a moment ago (the loader reads: an entry into the world, a new district): none until
                // LodOpenBackoffMs passed, so that the draw does not wait on each file in turn.
                if (g_backoffUntil && GetTickCount64() < g_backoffUntil) {
                    ++g_minute.backedOff;
                    return {nullptr, false, true};
                }
            }
            ++g_openedThisFrame;
            NoteMade(key);
            Level fresh;
            it = g_levels.emplace(key, fresh).first;
            if (!Load(it->second, root, index, level, now) && it->second.state != LevelState::kNotDrawable) {
                g_levels.erase(it);   // the cap: asked again later
                return {};
            }
        }
        Level& l = it->second;
        if (l.state == LevelState::kNotDrawable)
            return {};
        ++l.refs;
        l.idle = 0.0f;
        return {l.state == LevelState::kReady ? l.group : nullptr, true};
    }

    void Release(const CMapObj* root, uint32_t index, uint32_t level)
    {
        const auto it = g_levels.find(Key{root, index, level});
        if (it != g_levels.end() && it->second.refs)
            --it->second.refs;
    }

    const Level* Find(const CMapObj* root, uint32_t index, uint32_t level)
    {
        const auto it = g_levels.find(Key{root, index, level});
        return it == g_levels.end() ? nullptr : &it->second;
    }

    CMapObjGroup* Drawable(const CMapObj* root, uint32_t index, uint32_t level)
    {
        const auto it = g_levels.find(Key{root, index, level});
        if (it == g_levels.end() || it->second.state != LevelState::kReady || !it->second.group)
            return nullptr;
        Level& l = it->second;
        if (!l.textured) {
            if (!TexturesLoaded(root, l.group))
                return nullptr;
            l.textured = true;
        }
        return l.group;
    }

    void Tick(float seconds)
    {
        horizon::Tick(seconds);
        g_openedThisFrame = 0;
        MinuteLine();
        for (auto it = g_levels.begin(); it != g_levels.end();) {
            Level& l = it->second;
            if (l.group && l.state == LevelState::kReady) {
                l.group->m_timer += seconds;
                if (l.group->m_timer > kVertexBufferSeconds && l.group->m_vertsBlock) {
                    FreeVertexBuffers(l.group);
                    ++g_counters.vertexBuffersFreed;
                }
            }
            if (!l.refs && l.state != LevelState::kNotDrawable) {
                l.idle += seconds;
                if (l.idle > KeepSeconds()) {
                    FreeGroup(l);
                    if (g_freedAt.size() > 20000)
                        g_freedAt.clear();
                    g_freedAt[it->first] = GetTickCount64();
                    ++g_minute.freed;
                    it = g_levels.erase(it);
                    continue;
                }
            }
            ++it;
        }
    }

    void ReleaseRoot(const CMapObj* root)
    {
        // The slots standing in hold level groups of the root: their base objects back first.
        bases::ForgetRoot(root);
        horizon::ForgetRoot(root);
        auto it = g_levels.lower_bound(Key{root, 0, 0});
        while (it != g_levels.end() && std::get<0>(it->first) == root) {
            FreeGroup(it->second);
            it = g_levels.erase(it);
        }
        // Another root made at the address is not this one.
        auto freed = g_freedAt.lower_bound(Key{root, 0, 0});
        while (freed != g_freedAt.end() && std::get<0>(freed->first) == root)
            freed = g_freedAt.erase(freed);
        auto refused = g_refusedSize.lower_bound(Key{root, 0, 0});
        while (refused != g_refusedSize.end() && std::get<0>(refused->first) == root)
            refused = g_refusedSize.erase(refused);
    }

    Counters Now() { return g_counters; }

    void Forget()
    {
        for (auto& [key, l] : g_levels)
            FreeGroup(l);
        g_levels.clear();
        g_byGroup.clear();
        g_refusedSize.clear();
        ForgetStates();
        ResetDraws();
        bases::Forget();
        doodads::ForgetAll();
        horizon::Forget();
        g_counters = {};
        g_toldBudget = false;
        g_toldNotDrawable = 0;
    }
}
