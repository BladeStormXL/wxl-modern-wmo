// SPDX-License-Identifier: GPL-3.0-or-later
// The client's map object programs: 0-6 (6, the composite, only on the unified path). A newer shader id draws by the
// stock program of its family; the file's id stays beside the root.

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
}
