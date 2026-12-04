// SPDX-License-Identifier: GPL-3.0-or-later
// The LOD settings as the selection reads them, checked once at start.

#pragma once

#include "lod/Select.hpp"

#include <cstdint>

struct ModernWmoLodSettings;

namespace wxl_modern_wmo::lod
{
    // The values of the validated LOD behaviour. Each was a setting and is
    // frozen at the value installed on the test client on 2026-11-13, read from its ini (the installed values, not the older
    // defaults the ini's comments still name, 300 / 12 and 600 / 24 for levels 1 and 2: the code's defaults had moved to them).
    /// Level N+1 starts past max(kMinimum[N] yards, kFactor[N] x the group's bounding radius).
    inline constexpr float kMinimum[3] = {550.0f, 900.0f, 1200.0f};   // ini LodMin1..3 as installed
    inline constexpr float kFactor[3] = {20.0f, 36.0f, 48.0f};         // ini LodK1..3 as installed
    inline constexpr float kHysteresis = 0.85f;      // ini LodHysteresis as installed (0.850000024)
    inline constexpr float kFadeSeconds = 0.6f;      // ini LodFadeSeconds as installed: a level's pace at most
    inline constexpr float kFadeBandYards = 40.0f;   // ini LodFadeBand as installed
    inline constexpr float kFadeBandShare = 0.1f;    // ini LodFadeShare as installed (0.100000001)
    inline constexpr float kOrbitFall = 8.33f;       // ini LodOrbitFall as installed (8.32999992): the client's zoom speed
    inline constexpr float kOrbitRise = 8.33f;       // ini LodOrbitRise as installed (8.32999992)
    inline constexpr float kOrbitMax = 50.0f;        // ini LodOrbitMax as installed: the client's farthest zoom
    inline constexpr float kSnapUnseen = 0.3f;       // ini LodSnapUnseen as installed (0.300000012)
    inline constexpr float kPreloadYards = 60.0f;    // ini LodPreloadYards as installed

    struct Config
    {
        bool enabled = true;
        Thresholds thresholds;
        uint32_t memoryMb = 256;
        float fadeSeconds = 0.6f;   ///< a level's pace at most (0: swap at once, no band)
        float bandYards = 40.0f, bandShare = 0.1f;   ///< the band below each start a level comes in across (wxl/lod/Blend.hpp)
        float orbitFall = 8.33f, orbitRise = 8.33f, orbitMax = 50.0f;
        float preloadYards = 60.0f;   ///< a level asked for this far before its band
        float snapUnseen = 0.3f;    ///< unseen this long: the level taken at once
    };

    /// The constants and the remaining settings read into the config (logged once; LOD on only with its frame pass
    /// installed, `frame`); the config in use.
    void Configure(const ModernWmoLodSettings& s, bool frame);
    const Config& Current();
    /// The settings as /wxl set changes them: those followed at once are read through Live (Refresh, the store's
    /// pacing). Null until followed (the tests: the constants and the defaults).
    void Follow(const ModernWmoLodSettings* settings);
    const ModernWmoLodSettings* Live();
    /// A frame begins (main thread, before the level choices): LodDistanceScale, LodDistanceMode and the shares read
    /// from the followed settings, where the view's fog starts from the client and wxl-modern-adt (lod/ViewFog.hpp).
    void Refresh();
    /// LOD off (before its frame pass is installed, or its draw hook refused).
    void Disable();
}
