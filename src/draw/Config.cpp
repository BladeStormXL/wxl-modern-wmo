// SPDX-License-Identifier: GPL-3.0-or-later
// The draw's settings, read once and followed.

#include "draw/Config.hpp"

#include "draw/DiagnosticsSettings.hpp"
#include "draw/DrawSettings.hpp"

namespace wxl_modern_wmo::draw
{
    namespace
    {
        const ModernWmoDrawSettings* g_live = nullptr;
        const ModernWmoDiagnosticsSettings* g_liveDiagnostics = nullptr;
    }

    void Configure(const ModernWmoDrawSettings& draw, const ModernWmoDiagnosticsSettings& diagnostics)
    {
        g_config.decalBias = draw.DecalDepthBias > 0.0f ? draw.DecalDepthBias : 0.0f;
        g_config.decalSlope = draw.DecalSlopeBias > 0.0f ? draw.DecalSlopeBias : 0.0f;
        g_config.debug = diagnostics.Debug;
        g_config.drawStats = diagnostics.DrawStats;
        g_config.greenGuard = draw.GreenGuard;
        g_config.layerTint = draw.Layer23FadeTint;
    }

    void Follow(const ModernWmoDrawSettings* draw, const ModernWmoDiagnosticsSettings* diagnostics)
    {
        g_live = draw;
        g_liveDiagnostics = diagnostics;
    }

    const ModernWmoDrawSettings* Live() { return g_live; }
    const ModernWmoDiagnosticsSettings* LiveDiagnostics() { return g_liveDiagnostics; }
}
