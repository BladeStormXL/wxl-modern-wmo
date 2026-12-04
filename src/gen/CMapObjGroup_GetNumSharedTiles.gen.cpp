// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObjGroup::GetNumSharedTiles. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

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

    // CMapObjGroup::GetNumSharedTiles, Wow.exe 0x007C8BF0 (thiscall).
    uint32_t __fastcall CMapObjGroup_GetNumSharedTiles(CMapObjGroup* self, void* /* edx */)
    {
        if (self->m_numSharedTiles > 0) {
            return self->m_numSharedTiles;
        }

        int32_t count = 0;
        const SMOLTile* tile = self->m_liquidTileList;

        for (int32_t y = 0; y < self->m_liquidTiles.y; y++) {
            for (int32_t x = 0; x < self->m_liquidTiles.x; x++) {
                if ((tile->m_flags & 0xF) != 0xF && (tile->m_flags & 0x80)) {
                    count++;
                }

                tile++;
            }
        }

        self->m_numSharedTiles = count;
        return count;
    }
}
