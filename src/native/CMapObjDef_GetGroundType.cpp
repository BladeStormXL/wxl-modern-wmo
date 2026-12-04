// SPDX-License-Identifier: GPL-3.0-or-later
// The ground type of one face of one group of a placed map object, or -1 for none: the group is asked of the client
// (loaded groups only); a MOPY face gives its material byte's ground type, unchecked; an MPY2 face gives MOQG's value
// when it is flagged for it and MOQG covers it, else its u16 material's ground type, -1 past the root's materials.

#include "native/Natives.hpp"

#include "bind/Polys.hpp"

#include "wxl/formats/WmoFormat.hpp"
#include "wxl/offsets/CMapObj.hpp"

#include <cstdint>

namespace wxl_modern_wmo::native
{
    namespace
    {
        constexpr int32_t kNoGroundType = -1;

        /// CMapObj::GetGroup (thiscall): the root's group at `index`, null when it is not loaded; `acceptUnloaded` 0.
        using GetGroupFn = client::CMapObjGroup*(__fastcall*)(client::CMapObj* root, void* edx, int32_t index, int32_t acceptUnloaded);

        int32_t MaterialGroundType(const client::CMapObj* root, uint32_t material)
        {
            return static_cast<int32_t>(root->m_materialList[material].m_groundType);
        }
    }

    int32_t __fastcall CMapObjDef_GetGroundType(client::CMapObjDef* self, void*, uint32_t groupNum, uint16_t faceIndex)
    {
        namespace wmo = ::wxl::formats::wmo;

        client::CMapObj* root = self->m_owner;
        const auto getGroup = reinterpret_cast<GetGroupFn>(wxl::offsets::CMapObj::GetGroup);
        const client::CMapObjGroup* group = getGroup(root, nullptr, static_cast<int32_t>(groupNum), 0);
        if (!group || faceIndex >= static_cast<uint32_t>(group->m_polyListSize))
            return kNoGroundType;

        const uint32_t recordSize = bind::PolySize(group);
        if (recordSize != wmo::kWidePolySize)
            return MaterialGroundType(root, group->m_polyList[faceIndex].m_materialId);   // MOPY: no bound, as the client

        int32_t fromFile = 0;
        if (bind::QueryGroundType(group, faceIndex, fromFile))
            return fromFile;
        const uint32_t material = bind::FaceMaterial(group->m_polyList, faceIndex, recordSize,
                                                     static_cast<uint32_t>(root->m_materialsCount));
        if (bind::NoMaterial(material, recordSize))
            return kNoGroundType;
        return MaterialGroundType(root, material);
    }
}
