// SPDX-License-Identifier: GPL-3.0-or-later
// The level rule: starts by distance and radius, hysteresis on the way down, files and interiors.

#include "lod/Select.hpp"

#include <algorithm>

namespace wxl_modern_wmo::lod
{
    float Start(const Thresholds& t, uint32_t level, float radius)
    {
        const uint32_t k = std::min<uint32_t>(level, 3) - 1;
        const float fogNear = FogNear(t, k);
        const float start = std::max(fogNear >= 0.0f ? fogNear : t.minimum[k] * t.scale, t.factor[k] * radius * t.scale);
        // Past the third, each level twice as far as the one before; none past the fog's start in its rule.
        const float far = level > 3 ? start * static_cast<float>(1u << std::min<uint32_t>(level - 3, 16)) : start;
        return t.fog > 0.0f ? std::min(far, t.fog) : far;
    }

    uint32_t Select(const Thresholds& t, float distance, float radius, uint32_t levels, uint32_t current, bool viewerInside)
    {
        if (viewerInside || levels <= 1)
            return 0;
        levels = std::min(levels, kMaxLevels);
        current = std::min(current, levels - 1);
        uint32_t up = 0;
        for (uint32_t level = 1; level < levels; ++level)
            if (distance + t.lead > Start(t, level, radius))
                up = level;
        if (up >= current)
            return up;
        // Going down: the highest level at or below the current one whose band the distance is still in.
        uint32_t down = 0;
        for (uint32_t level = 1; level <= current; ++level)
            if (distance > t.hysteresis * Start(t, level, radius))
                down = level;
        return down;
    }

    Choice Resolve(uint32_t level, uint32_t hasFile, bool interior)
    {
        hasFile |= 1;
        if (!level || (hasFile >> level & 1))
            return {true, level};
        if (interior)
            return {false, level};
        uint32_t lower = level;
        while (lower && !(hasFile >> lower & 1))
            --lower;
        return {true, lower};
    }

    bool Sanitize(Thresholds& t)
    {
        bool same = true;
        for (uint32_t k = 0; k < 3; ++k)
        {
            if (!(t.minimum[k] >= 0.0f))
                t.minimum[k] = 0.0f, same = false;
            if (!(t.factor[k] >= 0.0f))
                t.factor[k] = 0.0f, same = false;
            if (k && t.minimum[k] < t.minimum[k - 1])
                t.minimum[k] = t.minimum[k - 1], same = false;
            if (k && t.factor[k] < t.factor[k - 1])
                t.factor[k] = t.factor[k - 1], same = false;
        }
        if (!(t.hysteresis > 0.0f && t.hysteresis <= 1.0f))
            t.hysteresis = t.hysteresis > 1.0f ? 1.0f : 0.85f, same = false;
        if (!(t.lead >= 0.0f))
            t.lead = 0.0f, same = false;
        if (!(t.scale > 0.0f))
            t.scale = 1.0f, same = false;
        for (uint32_t k = 0; k < 3; ++k) {
            if (!(t.view[k] >= 0.0f))
                t.view[k] = 0.0f, same = false;
            if (k && t.view[k] < t.view[k - 1])
                t.view[k] = t.view[k - 1], same = false;
        }
        if (!(t.fog >= 0.0f))
            t.fog = 0.0f, same = false;
        return same;
    }
}
