// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObjGroup::GenLiquidVerts. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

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

    // CMapObjGroup::GenLiquidVerts, Wow.exe 0x007C8C60 (thiscall).
    void __fastcall CMapObjGroup_GenLiquidVerts(CMapObjGroup* self, void* /* edx */)
    {
        float x = self->m_liquidCorner.x;
        float y = self->m_liquidCorner.y;
        C3Vector* out = self->m_liquidVertArray->m_verts.m_data;
        const SMOLiquidVert* vert = self->m_liquidVertexList;

        self->m_liquidHeight = vert->m_waterVert.m_height;
        self->m_liquidMaxHeight = vert->m_waterVert.m_height;

        for (int32_t row = 0; row < self->m_liquidVerts.y; row++) {
            for (int32_t col = 0; col < self->m_liquidVerts.x; col++) {
                float height = vert->m_waterVert.m_height;
                out->x = x;
                out->y = y;
                out->z = height;
                out++;

                self->m_liquidHeight = height <= self->m_liquidHeight ? height : self->m_liquidHeight;
                self->m_liquidMaxHeight = height < self->m_liquidMaxHeight ? self->m_liquidMaxHeight : height;

                vert++;
                x += 4.1666665f;
            }

            x = self->m_liquidCorner.x;
            y += 4.1666665f;
        }
    }
}
