// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::BuildLiquidIndices. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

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

    // CMapObj::BuildLiquidIndices, Wow.exe 0x007A7920 (thiscall).
    void __fastcall CMapObj_BuildLiquidIndices(CMapObj* self, void* /* edx */, CMapObjGroup * group, const TSGrowableArray_unsignedchar * sharedVerts, uint16_t ** indices, uint16_t baseVertex)
    {
        int32_t rowStride = group->m_liquidVerts.x + sharedVerts[0].m_count;
        uint16_t lastIndex = 0;
        int32_t inStrip = 0;
        uint32_t sharedRow = 0;
        int32_t outRow = 0;

        for (int32_t y = 0; y < group->m_liquidTiles.y; y++) {
            int32_t duplicate = 0;

            if (sharedRow < sharedVerts[1].m_count && sharedVerts[1].m_data[sharedRow] == y) {
                duplicate = 1;
                sharedRow++;
            }

            int32_t nextRow = baseVertex + rowStride;

            for (int32_t r = duplicate + 1; r; r--) {
                uint16_t top = outRow * rowStride + baseVertex;
                uint16_t bottom = nextRow + top;
                uint32_t sharedCol = 0;

                for (int32_t x = 0; x < group->m_liquidTiles.x; x++) {
                    uint8_t flags = group->m_liquidTileList[group->m_liquidTiles.x * y + x].m_flags;
                    int32_t visible = (flags & 0xF) != 0xF && !(flags & 0x80) ? 1 : 0;
                    int32_t duplicateCol = 0;

                    if (sharedCol < sharedVerts[0].m_count && sharedVerts[0].m_data[sharedCol] == x) {
                        duplicateCol = 1;
                        sharedCol++;
                    }

                    uint16_t bottomNext = bottom + 1;

                    for (int32_t c = duplicateCol + 1; c; c--) {
                        if (visible) {
                            if (!inStrip) {
                                inStrip = 1;
                                *(*indices)++ = top;
                                *(*indices)++ = top;
                                *(*indices)++ = bottom;
                            }

                            *(*indices)++ = top + 1;
                            **indices = bottomNext;
                            lastIndex = bottomNext;
                            (*indices)++;
                        } else if (inStrip) {
                            **indices = lastIndex;
                            inStrip = 0;
                            (*indices)++;
                        }

                        top++;
                        bottom++;
                        bottomNext++;
                    }
                }

                if (inStrip) {
                    *(*indices)++ = lastIndex;
                    inStrip = 0;
                }

                outRow++;
            }
        }
    }
}
