// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObjDef::GetGroundType. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CMapObj.hpp"

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto CMapObj_GetGroup = reinterpret_cast<CMapObjGroup *(__fastcall*)(CMapObj*, void*, int32_t, int32_t)>(::wxl::offsets::CMapObj::GetGroup);
        }
    }

    // CMapObjDef::GetGroundType, Wow.exe 0x007B39B0 (thiscall).
    int32_t __fastcall CMapObjDef_GetGroundType(CMapObjDef* self, void* /* edx */, uint32_t groupNum, uint16_t faceIndex)
    {
        CMapObjGroup* group = stock::CMapObj_GetGroup(self->m_owner, nullptr, groupNum, 0);

        if (group && faceIndex < group->m_polyListSize) {
            SMOPoly* poly = &group->m_polyList[faceIndex];

            if (poly) {
                return self->m_owner->m_materialList[poly->m_materialId].m_groundType;
            }
        }

        return -1;
    }
}
