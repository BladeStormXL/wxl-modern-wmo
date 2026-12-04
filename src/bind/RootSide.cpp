// SPDX-License-Identifier: GPL-3.0-or-later
// The sides by root: a fixed open-addressing table of pointers (backward-shift deletion), each side on the heap.

#include "bind/RootSide.hpp"

#include "wxl/Log.hpp"
#include "wxl/mem/Accounts.hpp"
#include "wxl/offsets/free/H.hpp"

#include <cstring>

#include <new>

namespace wxl_modern_wmo::bind
{
    namespace
    {
        constexpr uint32_t kSlots = 8192;
        RootSide* g_slots[kSlots] = {};
        uint32_t g_live = 0;
        bool g_toldFull = false;
        wxl::mem::Account g_account("wmo.root.side");

        uint32_t Home(const client::CMapObj* root)
        {
            const auto key = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(root));
            return (key >> 3) * 2654435761u % kSlots;
        }

        /// The slot holding a root's side, or the free slot it would take; kSlots when the table is full.
        uint32_t Find(const client::CMapObj* root)
        {
            uint32_t at = Home(root);
            for (uint32_t n = 0; n < kSlots; ++n, at = (at + 1) % kSlots)
                if (!g_slots[at] || g_slots[at]->root == root)
                    return at;
            return kSlots;
        }

        void Free(RootSide* side)
        {
            g_account.Free(SideBytes(*side));
            delete[] side->skyboxName;
            delete[] side->materials;
            delete side;
            --g_live;
        }

        void Remove(uint32_t at)
        {
            Free(g_slots[at]);
            g_slots[at] = nullptr;
            // Backward shift: the entries after it that probed past it move up, so every probe chain stays whole.
            for (uint32_t next = (at + 1) % kSlots; g_slots[next]; next = (next + 1) % kSlots)
            {
                const uint32_t home = Home(g_slots[next]->root);
                const bool between = at <= next ? (home <= at || home > next) : (home <= at && home > next);
                if (between)
                {
                    g_slots[at] = g_slots[next];
                    g_slots[next] = nullptr;
                    at = next;
                }
            }
        }
    }

    RootSide* AttachRoot(const client::CMapObj* root, uint32_t materials, bool skyboxName)
    {
        const uint32_t at = Find(root);
        if (at == kSlots)
        {
            if (!g_toldFull)
                wxl::Log::Warn("map objects: {} roots of newer clients at once, the most there is room for", kSlots);
            g_toldFull = true;
            return nullptr;
        }
        if (g_slots[at])
            Remove(at);
        const uint32_t again = Find(root);
        auto* side = new (std::nothrow) RootSide();
        if (!side)
            return nullptr;
        side->root = root;
        side->materialCount = materials;
        side->materials = materials ? new (std::nothrow) MaterialSide[materials]() : nullptr;
        side->skyboxName = skyboxName ? new (std::nothrow) char[kSkyboxNameSize]() : nullptr;
        if ((materials && !side->materials) || (skyboxName && !side->skyboxName))
        {
            delete[] side->materials;
            delete side;
            return nullptr;
        }
        g_slots[again] = side;
        ++g_live;
        g_account.Load(0, SideBytes(*side));
        return side;
    }

    RootSide* SideOf(const client::CMapObj* root)
    {
        if (!g_live)
            return nullptr;
        const uint32_t at = Find(root);
        return at < kSlots ? g_slots[at] : nullptr;
    }

    void ReleaseTextures(const client::CMapObj* root)
    {
        RootSide* side = SideOf(root);
        if (!side || !side->materials)
            return;
        const auto close = reinterpret_cast<void(__cdecl*)(void*)>(::wxl::offsets::HandleClose);
        for (uint32_t i = 0; i < side->materialCount; ++i)
            for (client::CTexture*& texture : side->materials[i].textures)
                if (texture) {
                    close(texture);
                    texture = nullptr;
                }
    }

    void ReleaseRoot(const client::CMapObj* root)
    {
        if (!g_live)
            return;
        const uint32_t at = Find(root);
        if (at < kSlots && g_slots[at])
            Remove(at);
    }

    void ReleaseAllRoots()
    {
        for (RootSide*& side : g_slots)
            if (side)
                Free(side), side = nullptr;
    }

    uint64_t SideBytes(const RootSide& side)
    {
        return sizeof side + uint64_t{side.materialCount} * sizeof(MaterialSide) +
               (side.skyboxName ? kSkyboxNameSize : 0);
    }

    uint32_t LiveRoots() { return g_live; }
}
