// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::CreateMaterials. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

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

    // SMOMaterial::Textures, inlined in Wow.exe: a function of its own here.
    static CTexture ** __cdecl SMOMaterial_Textures(SMOMaterial* self)
    {
        return reinterpret_cast<CTexture**>(&self->m_runTimeData[4 - 2 * sizeof(CTexture*) / sizeof(uint32_t)]);
    }

    // CMapObj::CreateMaterials, Wow.exe 0x007D72D0 (thiscall).
    void __fastcall CMapObj_CreateMaterials(CMapObj* self, void* /* edx */)
    {
        for (uint32_t i = 0; i < static_cast<uint32_t>(self->m_materialsCount); i++) {
            SMOMaterial_Textures(&(self->m_materialList[i]))[0] = nullptr;
            SMOMaterial_Textures(&(self->m_materialList[i]))[1] = nullptr;
        }
    }
}
