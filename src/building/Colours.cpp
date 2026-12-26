// SPDX-License-Identifier: GPL-3.0-or-later
// The copies by group.

#include "building/Colours.hpp"

#include "wxl/mem/Accounts.hpp"

#include <unordered_map>
#include <vector>

namespace wxl_modern_wmo::building::colours
{
    namespace
    {
        // MOHD: the door batches' colours are not lessened; the colours are ready for use. MOGP: the group has the first list.
        constexpr uint32_t kRootNoAttenuation = 0x1, kRootColorsFixed = 0x8, kGroupColors = 0x4;

        std::unordered_map<const client::CMapObjGroup*, std::vector<uint8_t>> g_kept;
        uint64_t g_bytes = 0;
        wxl::mem::Account g_account("wmo.group.colours");
    }

    bool Written(uint32_t rootFlags, uint32_t groupFlags, uint32_t doorBatches)
    {
        if (!(groupFlags & kGroupColors))
            return false;   // the client does not take the list
        return !(rootFlags & kRootColorsFixed) || (doorBatches && !(rootFlags & kRootNoAttenuation));
    }

    void Keep(const client::CMapObjGroup* group, const uint8_t* list, uint32_t size)
    {
        Drop(group);
        g_kept[group].assign(list, list + size);
        g_bytes += size;
        g_account.Load(size, size);
    }

    const uint8_t* Of(const client::CMapObjGroup* group, uint32_t& size)
    {
        const auto at = g_kept.find(group);
        if (at == g_kept.end())
            return nullptr;
        size = static_cast<uint32_t>(at->second.size());
        return at->second.data();
    }

    void Drop(const client::CMapObjGroup* group)
    {
        if (g_kept.empty())
            return;
        const auto at = g_kept.find(group);
        if (at == g_kept.end())
            return;
        g_bytes -= at->second.size();
        g_account.Free(at->second.size());
        g_kept.erase(at);
    }

    Held Now() { return {static_cast<uint32_t>(g_kept.size()), g_bytes}; }
}
