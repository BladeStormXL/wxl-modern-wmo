// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObjGroup::FixColorVertexAlpha. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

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

    // CMapObjGroup::FixColorVertexAlpha, Wow.exe 0x007D7380 (thiscall).
    void __fastcall CMapObjGroup_FixColorVertexAlpha(CMapObjGroup* self, void* /* edx */)
    {
        uint32_t firstExterior = self->m_transparencyBatchesCount ? self->m_batchList[self->m_transparencyBatchesCount - 1].m_vertexEnd + 1 : 0;

        for (uint32_t i = 0; i < static_cast<uint32_t>(self->m_colorVertexListSize); i++) {
            CImVector& color = self->m_colorVertexList[i];

            if (i >= firstExterior) {
                uint32_t alpha = color.a;
                uint32_t r = (color.r + ((alpha * color.r) >> 6)) >> 1;
                uint32_t g = (color.g + ((alpha * color.g) >> 6)) >> 1;
                uint32_t b = (color.b + ((alpha * color.b) >> 6)) >> 1;
                color.r = r > 0xFF ? 0xFF : r;
                color.g = g > 0xFF ? 0xFF : g;
                color.b = b > 0xFF ? 0xFF : b;
                color.a = 0xFF;
            } else {
                color.r >>= 1;
                color.g >>= 1;
                color.b >>= 1;
            }
        }
    }
}
