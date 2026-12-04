// SPDX-License-Identifier: GPL-3.0-or-later
// The program families and the macros of each permutation.

#include "draw/ProgramFamilies.hpp"

#include <cstddef>
#include <format>

namespace wxl_modern_wmo::draw::programs
{
    using limits::Kind;

    namespace
    {
        // The vertex families: the kinds the newer shaders draw by (the client's own T1 and T1_REFL have no program of ours).
        constexpr Family kFamilies[] = {
            {"WxlMapObjVertex_COMP", true, Kind::Comp, 0, false},
            {"WxlMapObjVertex_T1_ENV_T2", true, Kind::T1EnvT2, 0, false},
            {"WxlMapObjVertex_COMP_REFL", true, Kind::CompRefl, 0, false},
            {"WxlMapObjVertex_COMP_TERRAIN", true, Kind::CompTerrain, 0, false},
            {"WxlMapObjVertex_COMP_ALPHA", true, Kind::CompAlpha, 0, false},
            {"WxlMapObjVertex_FOUR", true, Kind::Four, 0, false},
            {"WxlMapObjVertex_T1_LOD", true, Kind::T1Lod, 0, false},
            // The pixel families of the newer shaders.
            {"WxlMapObj_7", false, Kind::CompRefl, 7, false},
            {"WxlMapObj_8", false, Kind::CompTerrain, 8, false},
            {"WxlMapObj_9", false, Kind::Comp, 9, false},
            {"WxlMapObj_11", false, Kind::T1EnvT2, 11, false},
            {"WxlMapObj_12", false, Kind::T1EnvT2, 12, false},
            {"WxlMapObj_13", false, Kind::Comp, 13, false},
            {"WxlMapObj_15", false, Kind::Comp, 15, false},
            {"WxlMapObj_17", false, Kind::T1EnvT2, 17, false},
            {"WxlMapObj_18", false, Kind::CompAlpha, 18, false},
            {"WxlMapObj_19", false, Kind::Comp, 19, false},
            {"WxlMapObj_20", false, Kind::CompAlpha, 20, false},
            {"WxlMapObj_21", false, Kind::T1Lod, 21, false},
            {"WxlMapObj_23", false, Kind::Four, 23, false},
            // The cross-fade variants: every form has one, the client's own five included (they stand in for the client's
            // pixel programs while a level fades).
            {"WxlMapObjFade_0", false, Kind::T1, 0, true},
            {"WxlMapObjFade_3", false, Kind::T1Refl, 3, true},
            {"WxlMapObjFade_4", false, Kind::T1, 4, true},
            {"WxlMapObjFade_5", false, Kind::T1Refl, 5, true},
            {"WxlMapObjFade_6", false, Kind::Comp, 6, true},
            {"WxlMapObjFade_7", false, Kind::CompRefl, 7, true},
            {"WxlMapObjFade_8", false, Kind::CompTerrain, 8, true},
            {"WxlMapObjFade_9", false, Kind::Comp, 9, true},
            {"WxlMapObjFade_11", false, Kind::T1EnvT2, 11, true},
            {"WxlMapObjFade_12", false, Kind::T1EnvT2, 12, true},
            {"WxlMapObjFade_13", false, Kind::Comp, 13, true},
            {"WxlMapObjFade_15", false, Kind::Comp, 15, true},
            {"WxlMapObjFade_17", false, Kind::T1EnvT2, 17, true},
            {"WxlMapObjFade_18", false, Kind::CompAlpha, 18, true},
            {"WxlMapObjFade_19", false, Kind::Comp, 19, true},
            {"WxlMapObjFade_20", false, Kind::CompAlpha, 20, true},
            {"WxlMapObjFade_21", false, Kind::T1Lod, 21, true},
            {"WxlMapObjFade_23", false, Kind::Four, 23, true},
        };
        constexpr uint32_t kCount = sizeof kFamilies / sizeof kFamilies[0];
    }

    uint32_t FamilyCount() { return kCount; }

    const Family& FamilyAt(uint32_t index) { return kFamilies[index < kCount ? index : 0]; }

    uint32_t VertexFamily(Kind kind)
    {
        for (uint32_t i = 0; i < kCount; ++i)
            if (kFamilies[i].vertex && kFamilies[i].kind == kind)
                return i;
        return kCount;
    }

    uint32_t PixelFamily(uint32_t form, bool fade)
    {
        for (uint32_t i = 0; i < kCount; ++i)
            if (!kFamilies[i].vertex && kFamilies[i].form == form && kFamilies[i].fade == fade)
                return i;
        return kCount;
    }

    std::string Macros(const Family& family, uint32_t permutation)
    {
        const auto kind = static_cast<uint32_t>(family.kind);
        if (family.vertex) {
            // Map objects have no bones: the bone slots repeat the light ones.
            const uint32_t lit = permutation % 2, rest = permutation / 2;
            return std::format("#define VERTEX 1\n#define KIND {}\n#define LIT {}\n#define LIGHTS {}\n#define SHADOW {}\n", kind, lit,
                               lit ? rest % 5 : 0, rest / 15);
        }
        // The filtering only matters where a shadow map is read.
        const uint32_t mode = permutation % 4, pcf = mode ? (permutation / 4) % 2 : 0, alphaTest = permutation / 8;
        return std::format("#define VERTEX 0\n#define KIND {}\n#define FORM {}\n#define FADE {}\n#define MODE {}\n#define PCF {}\n"
                           "#define ALPHATEST {}\n",
                           kind, family.form, family.fade ? 1 : 0, mode, pcf, alphaTest);
    }

    std::string Covers(const Family& family)
    {
        if (!family.vertex)
            return std::format("{}{}", family.form, family.fade ? " (cross-fade)" : "");
        std::string ids;
        for (uint32_t i = 0; i < kCount; ++i)
            if (!kFamilies[i].vertex && !kFamilies[i].fade && kFamilies[i].kind == family.kind)
                ids += (ids.empty() ? "" : ", ") + std::to_string(kFamilies[i].form);
        return ids;
    }
}
