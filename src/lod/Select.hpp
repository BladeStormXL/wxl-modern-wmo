// SPDX-License-Identifier: GPL-3.0-or-later
// The level a placement's group draws at, from its distance and size: device-free (no client type), the same rule for
// every renderer.

#pragma once

#include <cstdint>

namespace wxl_modern_wmo::lod
{
    inline constexpr uint32_t kMaxLevels = 8;   ///< MOHD numLod, the base included (retail roots: 5 at most)

    /// When each level starts: past max(near[L], factor[L] x the group's bounding radius x scale) for levels 1 to 3, each
    /// level past the third twice as far as the one before. A level is left for a lower one only below `hysteresis` x
    /// its start. near[L] is minimum[L] x scale; with `fog` set (LodDistanceMode 1), it is view[L] x fog, a share of
    /// where the end of the view's fog starts, and no level starts past `fog`: the coarsest is reached where the fog
    /// begins to hide the scene at the latest (the rule of wxl-modern-m2's src/lod/Select.hpp, to the letter).
    struct Thresholds
    {
        float minimum[3] = {550.0f, 900.0f, 1200.0f};
        float factor[3] = {20.0f, 36.0f, 48.0f};
        float hysteresis = 0.85f;
        float lead = 0.0f;   ///< yards a level is chosen earlier on the way out (the cross-fade's band); 0 or more
        float scale = 1.0f;  ///< the radius term times this, and the fixed minimums (LodDistanceScale)
        float view[3] = {0.0f, 0.0f, 0.0f};   ///< each level's near term as a share of `fog` (LodDistanceMode 1)
        float fog = 0.0f;    ///< yards where the end of the view's fog starts (its share of the far clip); 0: the fixed rule
    };

    /// Level index `k`'s (0 to 2) near term in the fog's rule: view[k] x fog; -1 in the fixed rule.
    inline float FogNear(const Thresholds& t, uint32_t k) { return t.fog > 0.0f ? t.view[k] * t.fog : -1.0f; }

    /// Where level `level` (1 or more) starts for a group of bounding radius `radius`.
    float Start(const Thresholds& t, uint32_t level, float radius);

    /// The level to draw at: the highest whose start the distance passes, going up at once and down only below the
    /// hysteresis band; 0 for a placement the camera is in. `levels` counts the base.
    uint32_t Select(const Thresholds& t, float distance, float radius, uint32_t levels, uint32_t current, bool viewerInside);

    /// What a group draws at a level: its own file at that level, the nearest lower level that has one (exterior
    /// groups), or nothing (an interior group without a file there).
    struct Choice
    {
        bool drawn = true;
        uint32_t level = 0;
    };
    /// `hasFile` bit L: the group has a file at level L (bit 0, the base, always).
    Choice Resolve(uint32_t level, uint32_t hasFile, bool interior);

    /// Thresholds made safe: negative values to 0, each level starting no earlier than the one below, the hysteresis
    /// in (0, 1]; true when nothing had to change.
    bool Sanitize(Thresholds& t);
}
