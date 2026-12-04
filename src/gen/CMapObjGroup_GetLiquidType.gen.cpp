// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObjGroup::GetLiquidType. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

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

    // CMapObjGroup::GetLiquidType, Wow.exe 0x007D7310 (thiscall).
    int32_t __fastcall CMapObjGroup_GetLiquidType(CMapObjGroup* self, void* /* edx */, uint32_t groupLiquid)
    {
        if (groupLiquid < 21 && groupLiquid) {
            switch ((groupLiquid - 1) & 3) {
                case 0:
                    return (self->m_flags & 0x80000) ? 14 : 13;

                case 1:
                    return 14;

                case 2:
                    return 19;

                case 3:
                    return 20;
            }
        }

        return groupLiquid;
    }
}
