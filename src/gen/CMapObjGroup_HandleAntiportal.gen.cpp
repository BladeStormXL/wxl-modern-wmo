// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObjGroup::HandleAntiportal. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/TSList.hpp"

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto CMapObj_AllocOccluder = reinterpret_cast<CMapObjOccluder *(__cdecl*)()>(::wxl::offsets::CMapObj::AllocOccluder);
            inline const auto TSList_CMapObjOccluder_TSGetExplicitLink_CMapObjOccluder_LinkToTail = reinterpret_cast<void(__fastcall*)(TSList_CMapObjOccluder_TSGetExplicitLink_CMapObjOccluder*, void*, CMapObjOccluder *)>(::wxl::offsets::TSList_DBCache_GuildStats_C_int_HASHKEY_INT_DBCACHEHASH_TSGetExplicitLink_DBCache_GuildStats_C_int_HASHKEY_INT_DBCACHEHASH::LinkToTail);
        }
    }

    // CMapObjGroup::HandleAntiportal, Wow.exe 0x007D81C0 (thiscall).
    void __fastcall CMapObjGroup_HandleAntiportal(CMapObjGroup* self, void* /* edx */)
    {
        for (uint32_t i = 0; i < static_cast<uint32_t>(self->m_polyListSize); i++) {
            C3Vector* verts[3];
            verts[0] = &self->m_vertexList[self->m_indices[3 * i]];
            verts[1] = &self->m_vertexList[self->m_indices[3 * i + 1]];
            verts[2] = &self->m_vertexList[self->m_indices[3 * i + 2]];

            float height = (verts[1]->z + verts[2]->z + verts[0]->z) * 0.33333334f;
            uint32_t above[3];
            uint32_t count = 0;

            if (height < verts[0]->z) {
                above[count++] = 0;
            }

            if (height < verts[1]->z) {
                above[count++] = 1;
            }

            if (height < verts[2]->z) {
                above[count++] = 2;
            }

            if (count >= 2) {
                CMapObjOccluder* occluder = stock::CMapObj_AllocOccluder();
                occluder->m_start = *verts[above[0]];
                occluder->m_end = *verts[above[1]];
                stock::TSList_CMapObjOccluder_TSGetExplicitLink_CMapObjOccluder_LinkToTail(&(self->m_occluderList), nullptr, occluder);
            }
        }

        self->m_extBatchCount = 0;
        self->m_intBatchCount = 0;
    }
}
