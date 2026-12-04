// SPDX-License-Identifier: GPL-3.0-or-later
// ApplyGlobalAmbient: MAVG's records (or the first MAVD one) are 48 bytes, color1 at +0x14, the doodad set at +0x24.

#include "bind/Ambient.hpp"

#include "bind/RootSide.hpp"

#include <cstring>

namespace wxl_modern_wmo::bind
{
    void ApplyGlobalAmbient(client::CMapObj* root)
    {
        const RootSide* side = SideOf(root);
        if (!side || !side->globalAmbient || !side->globalAmbientCount)
            return;
        const uint8_t* entry = side->globalAmbient;
        for (uint32_t i = 0; i < side->globalAmbientCount; ++i)
        {
            uint16_t set;
            std::memcpy(&set, side->globalAmbient + 48 * i + 0x24, 2);
            if (set == 0)
            {
                entry = side->globalAmbient + 48 * i;
                break;
            }
        }
        std::memcpy(&root->m_argbColor, entry + 0x14, sizeof root->m_argbColor);
    }
}
