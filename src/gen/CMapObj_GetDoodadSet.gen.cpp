// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::GetDoodadSet. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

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

    // CMapObj::GetDoodadSet, Wow.exe 0x007AEC30 (thiscall).
    int32_t __fastcall CMapObj_GetDoodadSet(CMapObj* self, void* /* edx */, uint32_t index)
    {
        if (!self->m_isGroupLoaded || index >= self->m_doodadDefCount) {
            return -1;
        }

        for (uint32_t i = 0; i < self->m_doodadSetCount; i++) {
            SMODoodadSet& set = self->m_doodadSetList[i];

            if (set.m_count && index >= set.m_startIdx && index <= set.m_count + set.m_startIdx - 1) {
                return i;
            }
        }

        return -1;
    }
}
