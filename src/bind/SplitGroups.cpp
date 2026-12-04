// SPDX-License-Identifier: GPL-3.0-or-later

#include "bind/SplitGroups.hpp"

#include "wxl/formats/WmoFormat.hpp"

#include <algorithm>

namespace wxl_modern_wmo::bind::split
{
    void Family(const uint16_t* parentPlus1, uint32_t count, uint32_t index, std::vector<uint32_t>& out)
    {
        out.clear();
        if (!parentPlus1 || index >= count) return;
        const uint32_t parent = parentPlus1[index] ? parentPlus1[index] - 1u : index;
        if (parent >= count) return;
        if (parent != index) out.push_back(parent);
        for (uint32_t g = 0; g < count; ++g)
            if (g != index && parentPlus1[g] == parent + 1u) out.push_back(g);
    }

    void ViewerStarts(const uint16_t* parentPlus1, uint32_t count, const uint32_t* groups, uint32_t groupCount, std::vector<uint32_t>& out)
    {
        out.assign(groups, groups + groupCount);
        if (!parentPlus1) return;
        for (uint32_t k = 0; k < groupCount; ++k)
        {
            const uint32_t g = groups[k];
            if (g >= count || !parentPlus1[g]) continue;
            const uint32_t parent = parentPlus1[g] - 1u;
            if (std::find(out.begin(), out.end(), parent) == out.end()) out.push_back(parent);
        }
    }

    uint16_t ParentPlus1(uint32_t flags2, uint32_t splitIndices, uint32_t count)
    {
        namespace wmo = ::wxl::formats::wmo;
        if (!(flags2 & wmo::kGroupFlags2SplitChild) || (flags2 & wmo::kGroupFlags2SplitParent)) return 0;
        const int16_t parent = static_cast<int16_t>(splitIndices & 0xFFFF);
        if (parent < 0 || static_cast<uint32_t>(parent) >= count || count > 0xFFFF) return 0;
        return static_cast<uint16_t>(parent + 1);
    }
}
