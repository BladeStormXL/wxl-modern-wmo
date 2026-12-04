// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::BuildLiquidVerts. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/free/W.hpp"

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto WriteLiquidVertex = reinterpret_cast<void(__stdcall*)(CMapObjGroup *, const C44Matrix &, const C3Vector &, const SMOLiquidVert *, const CImVector *, int32_t, float, int32_t *, uint32_t, C3Vector **, C3Vector **, CImVector **, C2Vector **, C2Vector **)>(::wxl::offsets::WriteLiquidVertex);
        }
    }

    // C3Vector::C3Vector, inlined in Wow.exe: a function of its own here.
    static void __cdecl C3Vector_ctor(C3Vector* self)
    {
        self->x = 0.0f;
        self->y = 0.0f;
        self->z = 0.0f;
    }

    // CMapObj::BuildLiquidVerts, Wow.exe 0x007A7CC0 (thiscall).
    uint16_t __fastcall CMapObj_BuildLiquidVerts(CMapObj* self, void* /* edx */, CMapObjGroup * group, const C44Matrix & matrix, const CImVector * color, int32_t magma, float texCoord1U, const TSGrowableArray_unsignedchar * sharedVerts, uint32_t stride, C3Vector ** position, C3Vector ** normal, CImVector ** vertexColor, C2Vector ** texCoord0, C2Vector ** texCoord1)
    {
        float y = group->m_liquidCorner.y;
        uint32_t sharedRow = 0;

        for (int32_t row = 0; row < group->m_liquidVerts.y; row++) {
            int32_t duplicateRow = 0;

            if (sharedRow < sharedVerts[1].m_count && sharedVerts[1].m_data[sharedRow] == row) {
                duplicateRow = 1;
                sharedRow++;
            }

            for (int32_t r = duplicateRow + 1; r; r--) {
                float x = group->m_liquidCorner.x;
                uint32_t sharedCol = 0;

                for (int32_t col = 0; col < group->m_liquidVerts.x; col++) {
                    const SMOLiquidVert* liquidVert = &group->m_liquidVertexList[group->m_liquidVerts.x * row + col];

                    C3Vector vertex = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t); return wxl_t; }();
                    vertex.x = x;
                    vertex.y = y;
                    vertex.z = liquidVert->m_waterVert.m_height;

                    int32_t duplicateCol = 0;

                    if (sharedCol < sharedVerts[0].m_count && sharedVerts[0].m_data[sharedCol] == col) {
                        duplicateCol = 1;
                        sharedCol++;
                    }

                    int32_t unused;

                    for (int32_t c = duplicateCol + 1; c; c--) {
                        stock::WriteLiquidVertex(group, matrix, vertex, liquidVert, color, magma, texCoord1U, &unused, stride, position, normal, vertexColor, texCoord0, texCoord1);
                    }

                    x += 4.1666665f;
                }
            }

            y += 4.1666665f;
        }

        return (group->m_liquidVerts.x + sharedVerts[0].m_count) * (sharedVerts[1].m_count + group->m_liquidVerts.y);
    }
}
