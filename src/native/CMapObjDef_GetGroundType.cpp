// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObjDef::GetGroundType: an MPY2 face's ground type from MOQG where it carries one, else its wide material's.

// baseline: gen/CMapObjDef_GetGroundType.gen.cpp 0xa7e2a1d2c47a52fb

#include "gen/Types.gen.hpp"
#include "bind/Polys.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CMapObj.hpp"

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        namespace stock
        {
            inline const auto CMapObj_GetGroup = reinterpret_cast<CMapObjGroup *(__fastcall*)(CMapObj*, void*, int32_t, int32_t)>(::wxl::offsets::CMapObj::GetGroup);
        }
    }

    // CMapObjDef::GetGroundType (wxl::offsets::CMapObjDef::GetGroundType, thiscall).
    int32_t __fastcall CMapObjDef_GetGroundType(CMapObjDef* self, void* /* edx */, uint32_t groupNum, uint16_t faceIndex)
    {
        CMapObjGroup* group = stock::CMapObj_GetGroup(self->m_owner, nullptr, groupNum, 0);

        if (group && faceIndex < group->m_polyListSize) {
            // MPY2: MOQG's ground type where the face carries one, else its material's (none: no ground type).
            int32_t groundType;
            if (bind::QueryGroundType(group, faceIndex, groundType)) {
                return groundType;
            }

            const uint32_t size = bind::PolySize(group);
            if (size == wxl::formats::wmo::kWidePolySize) {
                const uint32_t material = bind::FaceMaterial(group->m_polyList, faceIndex, size,
                                                             static_cast<uint32_t>(self->m_owner->m_materialsCount));
                return bind::NoMaterial(material, size) ? -1 : self->m_owner->m_materialList[material].m_groundType;
            }

            SMOPoly* poly = &group->m_polyList[faceIndex];

            if (poly) {
                return self->m_owner->m_materialList[poly->m_materialId].m_groundType;
            }
        }

        return -1;
    }
}
