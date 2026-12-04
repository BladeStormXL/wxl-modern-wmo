// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::IsAllDrawable. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/free/T.hpp"

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto CMapObj_IsAllLoaded = reinterpret_cast<int32_t(__fastcall*)(CMapObj*, void*)>(::wxl::offsets::CMapObj::IsAllLoaded);
            inline const auto TextureGetGxTex = reinterpret_cast<CGxTex *(__cdecl*)(CTexture *, int32_t, CStatus *)>(::wxl::offsets::TextureGetGxTex);
        }
    }

    // SMOMaterial::Textures, inlined in Wow.exe: a function of its own here.
    static CTexture ** __cdecl SMOMaterial_Textures(SMOMaterial* self)
    {
        return reinterpret_cast<CTexture**>(&self->m_runTimeData[4 - 2 * sizeof(CTexture*) / sizeof(uint32_t)]);
    }

    // CMapObj::IsAllDrawable, Wow.exe 0x007AF850 (thiscall).
    int32_t __fastcall CMapObj_IsAllDrawable(CMapObj* self, void* /* edx */)
    {
        int32_t loaded = stock::CMapObj_IsAllLoaded(self, nullptr);

        if (!loaded) {
            return loaded;
        }

        for (int32_t i = 0; i < self->m_materialsCount; i++) {
            CTexture* texture0 = SMOMaterial_Textures(&(self->m_materialList[i]))[0];

            if (texture0 && !stock::TextureGetGxTex(texture0, 0, nullptr)) {
                return 0;
            }

            CTexture* texture1 = SMOMaterial_Textures(&(self->m_materialList[i]))[1];

            if (texture1 && !stock::TextureGetGxTex(texture1, 0, nullptr)) {
                return 0;
            }
        }

        return 1;
    }
}
