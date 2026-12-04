// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::CreateMaterial. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CShaderEffect.hpp"

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto CMap_LoadTexture = reinterpret_cast<CTexture *(__cdecl*)(const char *)>(::wxl::offsets::CMap::LoadTexture);
            inline auto& CShaderEffect_s_enableShaders = *reinterpret_cast<int32_t*>(::wxl::offsets::CShaderEffect::s_enableShaders);
        }
    }

    // SMOMaterial::Textures, inlined in Wow.exe: a function of its own here.
    static CTexture ** __cdecl SMOMaterial_Textures(SMOMaterial* self)
    {
        return reinterpret_cast<CTexture**>(&self->m_runTimeData[4 - 2 * sizeof(CTexture*) / sizeof(uint32_t)]);
    }

    // CMapObj::CreateMaterial, Wow.exe 0x007D7710 (thiscall).
    void __fastcall CMapObj_CreateMaterial(CMapObj* self, void* /* edx */, uint8_t texture)
    {
        SMOMaterial& material = self->m_materialList[texture];

        if (SMOMaterial_Textures(&(material))[0]) {
            return;
        }

        const char* texture1 = &self->m_textureNameList[material.m_texture1];
        const char* texture2 = &self->m_textureNameList[material.m_texture2];

        if (!*texture1) {
            texture1 = "createcrappygreentexture.blp";
        }

        if (!stock::CShaderEffect_s_enableShaders) {
            texture2 = "";
        }

        switch (material.m_shader) {
            case 3:
            case 5:
            case 6:
                if (*texture2) {
                    break;
                }

                material.m_shader = 4;
                texture2 = nullptr;
                break;

            case 0:
            case 1:
            case 2:
            case 4:
                texture2 = nullptr;
                break;

            default:
                break;
        }

        SMOMaterial_Textures(&(material))[0] = stock::CMap_LoadTexture(texture1);

        if (texture2) {
            SMOMaterial_Textures(&(material))[1] = stock::CMap_LoadTexture(texture2);
        } else {
            SMOMaterial_Textures(&(material))[1] = nullptr;
        }
    }
}
