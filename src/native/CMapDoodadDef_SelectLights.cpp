// SPDX-License-Identifier: GPL-3.0-or-later
// CMapDoodadDef::SelectLights, wrapped: an interior doodad with a direction of its own (its MOLT light or its group's
// centre, bind/DoodadLight) lit along it; every other doodad lit by the client along its own directions.


#include "client/Types.hpp"
#include "bind/DoodadLight.hpp"
#include "native/Natives.hpp"

#include "wxl/offsets/CMapDoodadDef.hpp"
#include "wxl/offsets/CMapStaticEntity.hpp"

namespace wxl_modern_wmo::native
{
    using namespace client;

    decltype(&native::CMapDoodadDef_SelectLights) original::CMapDoodadDef_SelectLights =
        reinterpret_cast<decltype(&native::CMapDoodadDef_SelectLights)>(::wxl::offsets::CMapDoodadDef::SelectLights);

    // CMapDoodadDef::SelectLights (wxl::offsets::CMapDoodadDef::SelectLights, thiscall): the client's interior direction
    // (CMapStaticEntity::s_interiorSunDir, which it reads for an interior doodad, flag 0x2) set to the doodad's own for
    // the call, then put back.
    void __fastcall CMapDoodadDef_SelectLights(CMapDoodadDef* self, void* edx, CM2Lighting* lighting)
    {
        const C3Vector* own = (self->m_flags & 0x2) ? bind::doodadlight::Direction(self) : nullptr;
        if (!own) {
            original::CMapDoodadDef_SelectLights(self, edx, lighting);
            return;
        }
        C3Vector& interiorSunDir = *reinterpret_cast<C3Vector*>(::wxl::offsets::CMapStaticEntity::s_interiorSunDir);
        const C3Vector before = interiorSunDir;
        interiorSunDir = *own;
        original::CMapDoodadDef_SelectLights(self, edx, lighting);
        interiorSunDir = before;
    }
}
