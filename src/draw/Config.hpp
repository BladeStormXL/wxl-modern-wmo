// SPDX-License-Identifier: GPL-3.0-or-later
// The draw's settings as the draw reads them: the values read once at start, and the settings followed at once.

#pragma once

struct ModernWmoDiagnosticsSettings;
struct ModernWmoDrawSettings;

namespace wxl_modern_wmo::draw
{
    /// The settings read once at start (Configure).
    struct Config
    {
        float decalBias = 0.0f;    ///< constant depth bias of the batches lying on another's surface (draw/Decals.hpp); 0: none
        float decalSlope = 0.0f;   ///< and its slope-scaled part
        bool debug = false;        ///< the diagnostics that cost per batch (the level groups' draws told once each)
        bool greenGuard = true;    ///< the client's green placeholder emptied from a newer material's draw (draw/GreenWatch.hpp)
        bool drawStats = true;     ///< the colour pass's draws counted and timed one frame in eight (draw/DrawStats.hpp)
        float layerTint = 0.5843f; ///< the grey the four-layer shader fades its layers to by MOC2's alpha (draw/Retail.hpp)
    };

    inline Config g_config;

    /// The values read once at start, from the settings.
    void Configure(const ModernWmoDrawSettings& draw, const ModernWmoDiagnosticsSettings& diagnostics);

    /// The settings as /wxl set changes them: those followed at once are read through Live and LiveDiagnostics. Null
    /// until followed (the tests: the client's order of work).
    void Follow(const ModernWmoDrawSettings* draw, const ModernWmoDiagnosticsSettings* diagnostics);
    const ModernWmoDrawSettings* Live();
    const ModernWmoDiagnosticsSettings* LiveDiagnostics();
}
