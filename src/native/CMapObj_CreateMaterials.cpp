// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::CreateMaterials: a newer root's runtime area and shader ids kept beside it before the client writes its
// handles there.

// baseline: gen/CMapObj_CreateMaterials.gen.cpp 0x37d2539f3f8e9e5a

#include "gen/Types.gen.hpp"
#include "bind/RootSide.hpp"
#include "native/Natives.hpp"

#include <cstring>

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::gen;

    // SMOMaterial::Textures, inlined in Wow.exe: a function of its own here.
    static CTexture ** __cdecl SMOMaterial_Textures(SMOMaterial* self)
    {
        return reinterpret_cast<CTexture**>(&self->m_runTimeData[4 - 2 * sizeof(CTexture*) / sizeof(uint32_t)]);
    }

    // CMapObj::CreateMaterials, Wow.exe 0x007D72D0 (thiscall).
    void __fastcall CMapObj_CreateMaterials(CMapObj* self, void* /* edx */)
    {
        bind::RootSide* side = bind::SideOf(self);
        if (side && !side->savedMaterials)
        {
            const uint32_t n = side->materialCount < static_cast<uint32_t>(self->m_materialsCount)
                                   ? side->materialCount : static_cast<uint32_t>(self->m_materialsCount);
            for (uint32_t i = 0; i < n; i++) {
                std::memcpy(side->materials[i].runtime, SMOMaterial_Textures(&(self->m_materialList[i])), 8);
                side->materials[i].shader = self->m_materialList[i].m_shader;
            }
            side->savedMaterials = true;
        }
        for (uint32_t i = 0; i < static_cast<uint32_t>(self->m_materialsCount); i++) {
            SMOMaterial_Textures(&(self->m_materialList[i]))[0] = nullptr;
            SMOMaterial_Textures(&(self->m_materialList[i]))[1] = nullptr;
        }
    }
}
