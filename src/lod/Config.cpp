// SPDX-License-Identifier: GPL-3.0-or-later
// The LOD config from the settings.

#include "lod/Config.hpp"
#include "lod/Bases.hpp"
#include "lod/Doodads.hpp"

#include "lod/LodSettings.hpp"

#include "lod/ViewFog.hpp"

#include "wxl/Log.hpp"

#include <cmath>

#include <algorithm>

namespace wxl_modern_wmo::lod
{
    namespace
    {
        Config g_config;
        const ModernWmoLodSettings* g_live = nullptr;   // the settings as /wxl set changes them (LodDistanceScale followed at once)

        float ScaleOf(const ModernWmoLodSettings& s) { return std::clamp(s.LodDistanceScale, 0.1f, 2.0f); }
        float g_toldFog = -100.0f, g_toldScale = -1.0f;
        int g_toldMode = -1;

        /// The fog's rule (LodDistanceMode 1): its shares, made safe as Sanitize would, and where the fog starts (read from
        /// the client in a frame only: at start, the fixed rule until the first frame).
        void FogOf(const ModernWmoLodSettings& s, Thresholds& t, bool frame)
        {
            const bool fog = s.LodDistanceMode == 1;
            const float shares[3] = {s.LodFog1, s.LodFog2, s.LodFog3};
            for (uint32_t k = 0; k < 3; ++k) {
                t.view[k] = fog ? std::clamp(shares[k], 0.0f, 1.0f) : 0.0f;
                if (k && t.view[k] < t.view[k - 1])
                    t.view[k] = t.view[k - 1];
            }
            t.fog = fog && frame ? viewfog::Read().start : 0.0f;
        }
    }

    void Configure(const ModernWmoLodSettings& s, bool frame)
    {
        Config c;
        c.enabled = frame;
        for (uint32_t k = 0; k < 3; ++k)
            c.thresholds.minimum[k] = kMinimum[k], c.thresholds.factor[k] = kFactor[k];
        c.thresholds.hysteresis = kHysteresis;
        c.thresholds.scale = ScaleOf(s);
        FogOf(s, c.thresholds, false);
        c.thresholds.lead = 0.0f;   // the band is wxl/lod/Blend.hpp's now: a level comes in across it, not chosen earlier
        c.fadeSeconds = kFadeSeconds;
        c.bandYards = kFadeBandYards, c.bandShare = kFadeBandShare;
        c.orbitFall = kOrbitFall, c.orbitRise = kOrbitRise, c.orbitMax = kOrbitMax;
        c.snapUnseen = kSnapUnseen;
        c.preloadYards = kPreloadYards;
        c.memoryMb = static_cast<uint32_t>(s.LodMemoryMB > 0 ? s.LodMemoryMB : 0);
        Sanitize(c.thresholds);   // the constants are sane; kept for the scale's clamp and the fog shares
        g_config = c;
        wxl::Log::Info("map object LOD: every level's start times {} (LodDistanceScale): level 1 from max({} yd, {} radii), level 2 "
                       "from max({} yd, {} radii), level 3 from max({} yd, {} radii)", c.thresholds.scale,
                       c.thresholds.minimum[0] * c.thresholds.scale, c.thresholds.factor[0] * c.thresholds.scale,
                       c.thresholds.minimum[1] * c.thresholds.scale, c.thresholds.factor[1] * c.thresholds.scale,
                       c.thresholds.minimum[2] * c.thresholds.scale, c.thresholds.factor[2] * c.thresholds.scale);
        wxl::Log::Info("map object LOD cross-fade: pace {} s at most, band {} yards or {} of the start (a level's share following the "
                       "distance across it), distance from the camera's target less the camera's orbit (fall {} yd/s, rise {} yd/s, max {} yd), "
                       "{} s unseen takes the level at once, a level asked {} yards ahead (constants, lod/Config.hpp; hysteresis {}, for levels "
                       "of no band)",
                       c.fadeSeconds, c.bandYards, c.bandShare, c.orbitFall, c.orbitRise, c.orbitMax, c.snapUnseen, c.preloadYards,
                       c.thresholds.hysteresis);
        bases::Configure(s.LodBases && c.enabled, s.LodBaseMargin);
        doodads::Configure(s.LodInteriorDoodads && c.enabled, static_cast<uint32_t>(s.LodDoodadsPerFrame > 0 ? s.LodDoodadsPerFrame : 1));
    }

    void Follow(const ModernWmoLodSettings* settings) { g_live = settings; }

    const ModernWmoLodSettings* Live() { return g_live; }

    const Config& Current() { return g_config; }

    void Refresh()
    {
        if (!g_live)
            return;
        Thresholds& t = g_config.thresholds;
        t.scale = ScaleOf(*g_live);
        FogOf(*g_live, t, true);
        const int mode = t.fog > 0.0f ? 1 : 0;
        // Told at a change of rule or of scale, and when the fog's start moved by 10 yards since it was last told.
        if (mode != g_toldMode || t.scale != g_toldScale || (mode && std::fabs(t.fog - g_toldFog) >= 10.0f)) {
            g_toldMode = mode, g_toldFog = t.fog, g_toldScale = t.scale;
            const viewfog::Reading r = viewfog::Read();
            wxl::Log::Info("map object LOD: levels by {} (LodDistanceMode {}; far clip {:.0f} yd, the view's fog from {:.2f} of it{}, "
                           "LodDistanceScale {}): level 1 from {:.0f} yd, level 2 from {:.0f}, level 3 from {:.0f} (a small group's; "
                           "the scaled radii if larger{})",
                           mode ? "the view's fog" : "fixed yards", g_live->LodDistanceMode, r.farClip, r.share,
                           r.fromAdt ? ", wxl-modern-adt's RetailViewFogStart" : ", guessed: wxl-modern-adt's not read", t.scale,
                           Start(t, 1, 0.0f), Start(t, 2, 0.0f), Start(t, 3, 0.0f), mode ? ", none past the fog's start" : "");
        }
    }

    void Disable() { g_config.enabled = false; }
}
