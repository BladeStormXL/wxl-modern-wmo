// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::GetLiquidMaterial. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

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

    // CMapObj::GetLiquidMaterial, Wow.exe 0x007A6D70 (thiscall).
    SMOMaterial * __fastcall CMapObj_GetLiquidMaterial(CMapObj* self, void* /* edx */, int32_t groupIndex)
    {
        CMapObjGroup* group = stock::CMapObj_GetGroup(self, nullptr, groupIndex, 0);

        if (!group) {
            return nullptr;
        }

        return &self->m_materialList[static_cast<uint16_t>(group->m_liquidMaterialId)];
    }
}
