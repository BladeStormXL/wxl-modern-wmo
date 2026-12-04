// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObjGroup::FindLiquidType. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
        }
    }

    // CMapObjGroup::FindLiquidType, Wow.exe 0x007C8D80 (thiscall).
    int32_t __fastcall CMapObjGroup_FindLiquidType(CMapObjGroup* self, void* /* edx */)
    {
        int32_t count = self->m_liquidTiles.x * self->m_liquidTiles.y;

        for (int32_t i = 0; i < count; i++) {
            uint8_t type = self->m_liquidTileList[i].m_flags & 0xF;

            if (type != 0xF) {
                return type + 1;
            }
        }

        return 0;
    }
}
