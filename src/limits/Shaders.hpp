// SPDX-License-Identifier: GPL-3.0-or-later
// The client's map object programs: 0-6 (6, the composite, only on the unified path). A newer shader id draws by our
// programs of its form where they are made (programs/MapObj*.hlsl, compiled at start), else by the stock program of its
// family; the file's id stays beside the root.

#pragma once

#include <cstdint>

namespace wxl_modern_wmo::limits
{
    inline constexpr uint32_t kStockShaders = 7;
    inline constexpr uint32_t kShaderIds = 24;

    /// The stock program a newer shader's family draws by: two-layer ones by the composite where the root draws on
    /// the unified path (the classic path has no composite), the environment-metal ones by env metal, the rest diffuse.
    inline uint32_t StockFamily(uint32_t shader, bool unified)
    {
        const uint32_t twoLayer = unified ? 6 : 0;
        switch (shader)
        {
        case 7:  // TwoLayerEnvMetal
        case 11: // MaskedEnvMetal
        case 12: // EnvMetalEmissive
        case 17: // AdditiveMaskedEnvMetal
            return 5;
        case 13: // TwoLayerDiffuseOpaque
            return unified ? 6 : 4;
        case 8:  // TwoLayerTerrain
        case 15: // TwoLayerDiffuseEmissive
        case 18: // TwoLayerDiffuseMod2x
        case 19: // TwoLayerDiffuseMod2xNA
        case 20: // TwoLayerDiffuseAlpha
            return twoLayer;
        default: // DiffuseEmissive, the windows, DiffuseTerrain, Lod, Parallax, the four-layer one and later ids
            return 0;
        }
    }

    /// What our vertex program of a kind passes (the families of draw/ProgramFamilies.cpp keep the same kinds).
    enum class Kind : uint8_t
    {
        T1,          ///< the first coordinates (the client's MapObjDiffuse_T1)
        T1Refl,      ///< and the reflection (the client's MapObjDiffuse_T1_Refl)
        Comp,        ///< the first two coordinates (the client's MapObjDiffuse_Comp)
        T1EnvT2,     ///< the first, a sphere map's, the second
        CompRefl,    ///< the first two and the reflection
        CompTerrain, ///< the first and the object's plane (x, y times 0.24)
        CompAlpha,   ///< the first three (MOTV 3 from our stream)
        Four,        ///< the four (MOTV 3, 4 from our stream), a sphere map's, MOC2 as the second colour
        T1Lod,       ///< the first coordinates, lit by the scene alone (a level group has no vertex colours)
    };
    inline constexpr uint32_t kKinds = 9;

    /// A newer shader drawn by our programs: its vertex kind and the textures it reads (texture_1, texture_2,
    /// texture_3, then shader 23's six more).
    struct Effect
    {
        uint32_t shader = 0;
        Kind kind = Kind::T1;
        uint8_t textures = 0;
    };

    /// How a newer shader id draws: forms from a reconstruction of the retail map object programs (no retail program
    /// for them is in a readable build).
    struct Retail
    {
        bool drawn = false;           ///< by our programs
        Effect effect;                ///< when drawn
        const char* reason = nullptr; ///< when not: why it keeps its stock family's program
    };

    inline Retail RetailOf(uint32_t shader)
    {
        switch (shader)
        {
        case 7: return {true, {7, Kind::CompRefl, 3}, nullptr};
        case 8: return {true, {8, Kind::CompTerrain, 2}, nullptr};
        case 9: return {true, {9, Kind::Comp, 2}, nullptr};
        case 11: return {true, {11, Kind::T1EnvT2, 3}, nullptr};
        case 12: return {true, {12, Kind::T1EnvT2, 3}, nullptr};
        case 13: return {true, {13, Kind::Comp, 2}, nullptr};
        case 15: return {true, {15, Kind::Comp, 2}, nullptr};
        case 17: return {true, {17, Kind::T1EnvT2, 3}, nullptr};
        case 18: return {true, {18, Kind::CompAlpha, 3}, nullptr};
        case 19: return {true, {19, Kind::Comp, 2}, nullptr};
        case 20: return {true, {20, Kind::CompAlpha, 3}, nullptr};
        case 21: return {true, {21, Kind::T1Lod, 2}, nullptr};
        case 23: return {true, {23, Kind::Four, 9}, nullptr};
        case 10:
        case 14: return {false, {}, "a window effect whose program no source describes"};
        case 16: return {false, {}, "its form is the client's diffuse program"};
        case 22: return {false, {}, "parallax: its only description is an unverified reconstruction that needs screen-space derivatives"};
        default: return {false, {}, shader < kStockShaders ? "the client's own" : "an id no source describes"};
        }
    }

    /// The second colour or second coordinates a kind reads (the group's vertices then carry the client's two-layer
    /// format), and our stream (MOTV 3, 4, MOC2) beside them.
    inline bool TwoLayers(Kind k) { return k != Kind::T1 && k != Kind::T1Refl && k != Kind::T1Lod; }
    inline bool Streams(Kind k) { return k == Kind::CompAlpha || k == Kind::Four; }
}
