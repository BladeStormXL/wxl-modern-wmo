// SPDX-License-Identifier: GPL-3.0-or-later
// CMapDoodadDef::SelectLights: an interior doodad lit along its own direction (its MOLT light or its group's centre,
// bind/DoodadLight), else along the client's interior direction.

// baseline: gen/CMapDoodadDef_SelectLights.gen.cpp 0x196e9e09d5b4b8d3

#include "gen/Types.gen.hpp"
#include "bind/DoodadLight.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CM2Lighting.hpp"
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapStaticEntity.hpp"
#include "wxl/offsets/DayNight.hpp"

namespace wxl_modern_wmo::native
{
    using namespace gen;

    namespace
    {
        namespace stock
        {
            inline const auto CM2Lighting_AddAmbient = reinterpret_cast<void(__fastcall*)(CM2Lighting*, void*, const C3Vector &)>(::wxl::offsets::CM2Lighting::AddAmbient);
            inline const auto CM2Lighting_AddDiffuse = reinterpret_cast<void(__fastcall*)(CM2Lighting*, void*, const C3Vector &, const C3Vector &)>(::wxl::offsets::CM2Lighting::AddDiffuse);
            inline const auto DayNight_GetInfo = reinterpret_cast<DayNight::DNInfo *(__cdecl*)()>(::wxl::offsets::DayNight::GetInfo);
            inline const auto CM2Lighting_SetFog = reinterpret_cast<void(__fastcall*)(CM2Lighting*, void*, const C3Vector &, float, float, float)>(::wxl::offsets::CM2Lighting::SetFog_834990);
            inline auto& CMapStaticEntity_s_interiorSunDir = *reinterpret_cast<C3Vector*>(::wxl::offsets::CMapStaticEntity::s_interiorSunDir);
            inline auto& CMap_s_mapLight = *reinterpret_cast<CMapLight **>(::wxl::offsets::CMap::s_mapLight);
        }
    }

    // C3Vector::C3Vector, inlined in Wow.exe: a function of its own here.
    static void __cdecl C3Vector_ctor(C3Vector* self, const CImVector & color)
    {
        self->x = color.r * 0.0039215689f;
        self->y = color.g * 0.0039215689f;
        self->z = 0.0039215689f * color.b;
    }

    // CM2Lighting::SetFog, inlined in Wow.exe: a function of its own here.
    static void __cdecl CM2Lighting_SetFog(CM2Lighting* self, const C3Vector & color, float start, float end, float density)
    {
        self->m_fogStart = start;
        self->m_fogEnd = end;
        self->m_fogScale = 1.0f / (end - start);
        self->m_fogDensity = density;
        self->m_fogColor = color;
    }

    // CMapDoodadDef::SelectLights (wxl::offsets::CMapDoodadDef::SelectLights, thiscall): an interior doodad lit along its own direction
    // when it has one.
    void __fastcall CMapDoodadDef_SelectLights(CMapDoodadDef* self, void* /* edx */, CM2Lighting * lighting)
    {
        if (self->m_flags & 0x2) {
            stock::CM2Lighting_AddAmbient(lighting, nullptr, [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, self->m_m2AmbientColor); return wxl_t; }());
            const C3Vector* own = bind::doodadlight::Direction(self);
            stock::CM2Lighting_AddDiffuse(lighting, nullptr, [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, self->m_m2DiffuseColor); return wxl_t; }(), own ? *own : stock::CMapStaticEntity_s_interiorSunDir);
        } else {
            CM2Light* light = &stock::CMap_s_mapLight->m_light;
            stock::CM2Lighting_AddAmbient(lighting, nullptr, light->m_ambColor);

            float scale = self->m_diffuseLightScale;
            C3Vector dir = light->m_dir;
            stock::CM2Lighting_AddDiffuse(lighting, nullptr, C3Vector(light->m_dirColor.x * scale, light->m_dirColor.y * scale, scale * light->m_dirColor.z), dir);
        }

        DayNight::DNInfo* dayNight = stock::DayNight_GetInfo();

        if (self->m_flags & 0x8000) {
            stock::CM2Lighting_SetFog(lighting, nullptr, [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, dayNight->m_fogInterior.m_color); return wxl_t; }(), dayNight->m_fogInterior.m_start, dayNight->m_fogInterior.m_end, dayNight->m_fogInterior.m_density);
        } else {
            CM2Lighting_SetFog(lighting, [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, dayNight->m_fog.m_color); return wxl_t; }(), dayNight->m_fog.m_start, dayNight->m_fog.m_end, dayNight->m_fog.m_density);
        }

        if (self->m_flags & 0x2) {
            lighting->m_flags |= 0x8;
        } else {
            lighting->m_flags &= ~0x8;
        }
    }
}
