// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::UpdateMaterials. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <cmath>
#include <new>
#include <typeinfo>
#include "wxl/offsets/DayNight.hpp"

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto DayNight_GetInfo = reinterpret_cast<DayNight::DNInfo *(__cdecl*)()>(::wxl::offsets::DayNight::GetInfo);
        }
    }

    // CMath::fint_, inlined in Wow.exe: a function of its own here.
    static int32_t __cdecl CMath_fint(float f)
    {
        return static_cast<int32_t>(lrintf(f));
    }

    // CMapObj::UpdateMaterials, Wow.exe 0x007A8520 (thiscall).
    void __fastcall CMapObj_UpdateMaterials(CMapObj* self, void* /* edx */)
    {
        DayNight::DNInfo* info = stock::DayNight_GetInfo();

        for (uint32_t i = 0; i < static_cast<uint32_t>(self->m_materialsCount); i++) {
            if (self->m_materialList[i].m_flags & 0x10) {
                self->m_materialList[i].m_frameSidnColor = self->m_materialList[i].m_sidnColor;

                int32_t scale = CMath_fint(info->m_curve0 * 255.0f - 0.5f);
                CImVector& color = self->m_materialList[i].m_frameSidnColor;
                uint8_t r = static_cast<uint8_t>((scale * color.r) >> 8);
                uint8_t g = static_cast<uint8_t>((scale * color.g) >> 8);
                uint8_t b = static_cast<uint8_t>((scale * color.b) >> 8);
                color.b = b;
                color.g = g;
                color.r = r;
                color.a = 0;
            }
        }
    }
}
